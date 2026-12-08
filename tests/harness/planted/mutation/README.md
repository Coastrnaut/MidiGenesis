# Planted mutation-driver inputs (MG-966)

Read only by `governance.r7_harness_mutation_driver`. The stand-ins are tiny cmake -P scripts: `old_standin.cmake` and
`new_standin.cmake` pass only on `inputs/good.txt`; `new_lenient.cmake` passes on everything (a planted defect).

| file | expected driver result |
|---|---|
| agree.cases | `mutation run: OK cases=5` |
| mismatch.cases | FAILED: new passes while old fails |
| notrun.cases | FAILED: old side cannot start (not_run) |
| map_good.md + tiny_new.cpp (+ agree.cases) | `assertion map: OK` |
| map_missing_row.md | ERROR: a row is missing |
| map_unknown_id.md | ERROR: new id not found in the new source |
| map_no_inv.md (+ agree.cases) | ERROR: a group without an inverted-condition case |
| snap_before.txt vs snap_before.txt | `properties: OK` |
| snap_before.txt vs snap_changed.txt | DIFF (RUN_SERIAL) |
| snap_before.txt vs snap_missing.txt | MISSING |
| snap_before.txt vs snap_added.txt with ADDED | `properties: OK` |
