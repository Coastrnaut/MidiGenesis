old: tests/r6/holdout/test_holdout_unsealed.py assertions: 25 new: tests/r6/holdout/holdout_unsealed_check.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) (tests/r6/experiments.cmake, included inside the Python3_FOUND block of tests/governance/CMakeLists.txt; registered with mg_r7_converted_test on the mg_core_tests runner; TIMEOUT 300 and PASS_REGULAR_EXPRESSION "<test name>: OK" kept)

Counting rule (T3): one site per `c.expect(` call (25 sites); every row is `exact`: each condition, constant, outcome
string, exit code, file count and message is copied. Subjects (subprocesses, as before): the retained
`python -I scripts/experiments/corpus.py holdout unseal` (T4, unchanged) on the synthetic stand-in set in the scratch
folder under the build tree (holdout_standin.cpp, the port of standin.py), and the verification, which MG-913 moved to
`midigenesis_studio_core studio corpus holdout-verify --root` (same outcome strings and exit codes as the old
`corpus.py holdout verify`). The real sealed set is never opened. Like `S.Checks`, every check runs and the OK line is
printed only when all pass.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 21 | "AC1 unsealed exit 0": returncode 0 and outcome "unsealed" | clean | HU-001 | exact |
| 22 | "AC1 summary names 72 files and the set hash" | clean | HU-002 | exact |
| 25 | "AC1 the holdout folder holds the 72 files, the hash file and the record" | clean | HU-003 | exact |
| 27 | "AC1 every copied file is byte-identical to the sealed one" | clean | HU-004 | exact |
| 30 | "AC1 record schema/count": schema midigenesis.r6.holdout_unseal.v1 and files 72 | clean | HU-005 | exact |
| 31 | "AC1 record names the evidence source commit" | clean | HU-006 | exact |
| 32 | "AC1 record fields": evidence_build_sha256 64 chars, songs_checked 12, excluded [], users [E43, E63] | clean | HU-007 | exact |
| 34 | "FR-005 record holds no path or file content" | clean | HU-008 | exact |
| 37 | "verify before commit": outcome "unseal_not_committed" | clean | HU-009 | exact |
| 40 | "AC5 verified": returncode 0 and outcome "verified" | clean | HU-010 | exact |
| 44 | "AC5 one-byte change": outcome "holdout_hash_mismatch" naming sidecars/brief-11.targets.json | clean | HU-011 | exact |
| 54 | "AC2 mismatch named": returncode 0, outcome "holdout_hash_mismatch", problems name songs/song-03.mgl | mismatch | HU-012 | exact |
| 56 | "AC2 nothing copied": holdout folder == [sealed.sha256] | mismatch | HU-013 | exact |
| 57 | "AC2 the mismatched file is not repaired" | mismatch | HU-014 | exact |
| 58 | "FR-003 entries record not_estimable: holdout_hash_mismatch" | mismatch | HU-015 | exact |
| 65 | "AC3 missing named": returncode 0, outcome "holdout_files_missing", problems name briefs/brief-07.md | mismatch | HU-016 | exact |
| 67 | "AC3 nothing copied" | mismatch | HU-017 | exact |
| 74 | "AC4 unsealed": returncode 0 and outcome "unsealed" | excluded | HU-018 | exact |
| 75 | "AC4 excluded with its diagnostic": one entry, file songs/song-05.mgl, code starts with mgl.parse. | excluded | HU-019 | exact |
| 77 | "AC4 the invalid song is copied unchanged (never repaired)" | excluded | HU-020 | exact |
| 83 | "exit 2 without --from" | exits | HU-021 | exact |
| 85 | "exit 3 for an unreadable source folder" | exits | HU-022 | exact |
| 88 | "exit 5 for a malformed sealed.sha256" | exits | HU-023 | exact |
| 89 | "malformed hash file: nothing copied" | exits | HU-024 | exact |
| 95 | "repository holdout state sealed or verified": returncode 0 and outcome in (sealed, verified) | repository | HU-025 | exact |
