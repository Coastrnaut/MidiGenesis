old: tests/r6/evidence_build/test_evidence_build_record.py assertions: 8 new: tests/r6/evidence_build/evidence_build.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change)

Counting rule (MG-970 research R6): one site per `c.outcome`/`c.expect` call, a loop body counted once, plus the one
site of planted.py (Checks.outcome's expect, line 174) shared by the three checks (spec 7+1). Subject: `mg_evidence
build check record` run as a subprocess on planted git repositories (tests/r6/hb/hb_planted_repo.h, the counterpart
of planted.py); the old side ran `evidence.py build-check record`, which MG-889/MG-950 migrated to `mg_evidence build`.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 35 | no record -> pre_freeze | record | EBR-001 | exact |
| 40 | each build input changed after the freeze -> build_input_after_freeze naming the sha and path | record | EBR-002 | exact |
| 45 | docs, tests/**/CMakeLists.txt, tests/**/*.cmake and scripts/experiments pass | record | EBR-003 | exact |
| 53 | a newer record after the change passes | record | EBR-004 | exact |
| 58 | unknown source_commit -> history_missing | record | EBR-005 | exact |
| 65 | a record without a field is incomplete (release.compiler) | record | EBR-006 | exact |
| 69 | live check on this repository (ok or pre_freeze) | live | EBR-007 | exact |
| planted.py:174 | Checks.outcome: exit 0, outcome and names; the planted repository is usable | record | EBR-008 | equivalent |

Equivalent row: EBR-008: the old shared helper's expect is the new outcome() helper (same exit/outcome/names rule, its
id passed by the caller); the literal EBR-008 asserts the planted repository (git init and config) succeeded, which the
old helper assumed. The live check passes `--root <source>`, the repository the test was built from.
