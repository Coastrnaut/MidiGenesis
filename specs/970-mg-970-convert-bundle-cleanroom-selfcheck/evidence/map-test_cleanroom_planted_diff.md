old: tests/r6/pipeline/cleanroom/test_cleanroom_planted_diff.py assertions: 14 new: tests/r6/pipeline/cleanroom/cleanroom_planted_diff.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change: the converted programs need the mg_evidence target; the old form ran evidence.py, and mg_evidence as a second tool when given)

Counting rule (MG-970 research R6): one site per `f.append` call in the old file, a loop body counted once. Subject:
`mg_evidence cleanroom` (and `bundle write`, `run-all`) run as a subprocess; planted zips written with the test-only
tests/r6/hb/hb_zip writer. The old side ran the cases once per tool (MG-953); the lifecycle's clean room ran the planted
root's own evidence.py. The converted test runs the migrated tool only. The skip line for a build without
midigenesis_ws is kept as it was (not an assertion).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 37 | compare helper: exit 0 and the wanted outcome (changed byte, removed, added, edited bundle) | diffs | CRP-001 | exact |
| 39 | compare helper: content_differences equal the wanted list (path, kind, offset 4) | diffs | CRP-002 | exact |
| 117 | edited bundle: invalid names the candidate | diffs | CRP-003 | exact |
| 129 | exit codes: no arguments 2, no reference 2, candidate and commit 2, dev-bin without commit 2, missing 3, not a zip 3, no manifest 5 | exits | CRP-004 | exact |
| 132 | a --studio-core binary is given (else the lifecycle did not run) | exits | CRP-005 | exact |
| 56 | lifecycle: the reference run-all exits 0 and writes bundle.zip | lifecycle | CRP-006 | equivalent |
| 63 | dev clean room: exit 0, outcome identical | lifecycle | CRP-007 | exact |
| 66 | dev clean room: mode dev, commit is HEAD | lifecycle | CRP-008 | exact |
| 68 | dev clean room: worktree_removed and main_checkout.unchanged true | lifecycle | CRP-009 | exact |
| 71 | HEAD, branches, worktrees and status of the planted root unchanged | lifecycle | CRP-010 | exact |
| 73 | the clean-room worktree folder is gone | lifecycle | CRP-011 | exact |
| 80 | a commit of 40 zeros: exit 0, cleanroom_failed at worktree_add | badcommit | CRP-012 | exact |
| 83 | only report folders added under out/cleanroom | badcommit | CRP-013 | exact |
| 85 | the bad commit leaves status and worktrees unchanged | badcommit | CRP-014 | exact |

Equivalent row: CRP-006 runs the reference pipeline with `mg_evidence run-all` (the old side ran the planted root's
evidence.py run-all); the clean room itself was already mg_evidence's own driver in the old mg_evidence pass.
