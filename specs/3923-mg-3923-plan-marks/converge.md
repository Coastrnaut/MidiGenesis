# MG-3923 converge (2026-12-22, slot 5, reading only)

Read spec.md, plan.md, tasks.md, src/cli/studio/studio_album_export.cpp (:231-235, :303, :385, :1355),
src/midi/plan_marks.cpp (MG-2723 writer and reader) and tests/cli/studio/export/plan_marks_roundtrip_check.cpp (registered
backlog.cap_0502.ac05_plan_fields_round_trip_midi; passes after the 2026-12-22 test fix). Constitution: plan marks in
mg_core (Qt-free); studio CLI only wires the option; offline.

| Item | Met by | Result |
|---|---|---|
| FR-001 with --song-marks, mid and the package's full_composition.mid carry the sections and motifs | studio_album_export.cpp:303 addPlanMarks (mid), :385 opt.planMarks (package); test (1) and the package check (:248-249) | met |
| FR-002 import restores sections and motifs equal to the exported ones | plan_marks.cpp readPlanMarks; test planMiss over chords, sections (label, type, start, bars, energy, tension), motifs, roles; 0 ignored marks on the clean read back | met |
| FR-003 unreadable mark left out with import.plan_mark_ignored, track and tick | plan_marks.cpp:125-128; test (3) one warning, three sections kept | met |
| FR-004 without song marks the bytes are unchanged; files without plan marks import as before | test (2) equals compositionToSmf alone and has no mg:section; reader only acts on mg: text events | met (the second half by code reading, LOW) |
| FR-005 planted `energy-dropped` refused | test (4) | met |
| FR-006 offline | in-process test | met |
| SC-001 all 5 plan fields equal | test (1) planMiss | met |
| SC-002 no marks, bytes equal compositionToSmf | test (2) | met |
| SC-003 1 warning for 1 malformed mark | test (3) | met |
| US1/AC1-AC4 | as SC-001, SC-002, SC-003, FR-005 | met |
| Edge: no sections and no motifs gives no plan mark | addPlanMarks writes one mark per section/motif | met in code, no test (LOW) |
| Edge: plan marks plus plain section markers | plain markers still written by addSongMarks; the reader prefers the plan marks | met in code, no test (LOW) |
| Contract: song_marks description names sections and motifs | :1355 | met; the generated catalogue (tests/resources/generated/reference/cli/command-catalog.md) is stale until T005 runs, so governance.r6_studio_catalog_docs fails |
| Existing task T005 regeneration | open, handed to the lead per the cmake/regen_generated.cmake header | open (not a new finding) |

Outcome: no new gap; tasks.md unchanged. The feature is not ready to record until T005 (lead's regeneration on main) is done.
