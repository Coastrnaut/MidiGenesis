# MG-3922 converge (2026-12-22, slot 5, reading only)

Read spec.md, plan.md, tasks.md, src/cli/studio/studio_core.cpp:385-410 (writeOutput), src/export/part_clip.cpp:21 and
tests/cli/studio/export/atomic_export_check.cpp (registered backlog.cap_0502.ac04_atomic_export; passing in run t4).
Constitution: no Qt in mg_core (part_clip.cpp is mg_core and uses midi::writeFileAtomic); offline; the fault switch is
test-only (no product host sets exportFaults).

| Item | Met by | Result |
|---|---|---|
| FR-001 failure at create, write, flush or replace keeps the old bytes and leaves no temporary file | studio_core.cpp:393-406 (saveAtomic with failAt, studio.io.output); test :187-199 old bytes and folder names per step, both formats | met |
| FR-002 failure after the replace leaves the complete new file | studio_core.cpp:402-403 io.folder_flush warning, written; test :202-212 | met |
| FR-003 no failure equals the same version exported to an empty folder | test reference comparison | met |
| FR-004 planted `partial-write` refused | test :217-219 | met |
| FR-005 every export write goes through the atomic writer | part_clip.cpp:21 moved to writeFileAtomic; writeOutput uses writeTextAtomic/saveAtomic. Remaining direct std::ofstream writes in src/cli/studio are not export writes (studio_listen.cpp:63, studio_metric_cards.cpp:72, studio_stats_validate.cpp:24, studio_theory_fixtures.cpp:87/352) | met for the export scope (LOW note: those writers are outside this feature) |
| FR-006 exports without failure keep bytes; offline | no-fault path unchanged (writeTextAtomic); in-process test | met |
| SC-001 5 of 5 fault points, both formats | test loops 4 steps + FolderFlush over {mid, musicxml} | met |
| SC-002 0 temporary files after 10 failed exports | test :230 `failedExports == 10 && leftovers == 0` | met |
| SC-003 planted fault refused | test :219 | met |
| US1/AC1 | as FR-001 | met |
| US1/AC2 folder flush | as FR-002 (AC2 wording adjusted at implement, noted in tasks.md T006) | met |
| US1/AC3 | as FR-003 | met |
| US1/AC4 | as FR-004 | met |
| US1/AC5 kill case named in the log | test :228-229 names core.util_save_atomic_kill and the MG-1041 bundle tests | met |
| Edge: target does not exist yet, failed save leaves no file | saveAtomic removes its temporary; the test only runs the fault steps on an existing target | met in code, no test (LOW) |
| Edge: package export replace | named in the log (MG-1041 bundle tests) | met |
| Edge: direct-write export path moved | part_clip.cpp writeAll | met |

Outcome: converged; two LOW notes. tasks.md unchanged.
