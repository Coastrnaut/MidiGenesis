old: tests/r6/evidence_build/test_evidence_build_configurations.py assertions: 10 new: tests/r6/evidence_build/evidence_build.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change)

Counting rule as in map-test_evidence_build_record.md (the planted_with helper's outcome, line 23, is one site; its
call sites are listed as extra rows so every new id is named). Subject: `mg_evidence build check configurations` and
`mg_evidence preflight` as subprocesses; the in-process calls are re-expressed (spec clarification 2).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 23 | planted_with: the record gives the wanted outcome naming the fields (complete record -> ok) | config | EBC-002 | exact |
| 34 | no record -> pre_freeze | config | EBC-001 | exact |
| 40 | missing each RECORD_FIELDS member -> record_incomplete | config | EBC-003 | equivalent |
| 45 | missing each CONFIG_FIELDS member of each configuration -> record_incomplete | config | EBC-004 | equivalent |
| 48 | two configurations only -> record_incomplete | config | EBC-005 | exact |
| 56 | fp, Qt, compiler and bin-root variants -> fp_split_wrong, qt_split_wrong, compiler_differs, built_outside_bin_root | config | EBC-006 | exact |
| 82 | tempo branch undecided -> parser_inputs_undecided | config | EBC-007 | exact |
| 85 | key branch must be merged -> parser_inputs_undecided | config | EBC-008 | exact |
| 92 | config_record reads the CLIs' own --version --json (compiler, Release) | runner | EBC-016 | equivalent |
| 94 | config_record names a sourceCommit other than the freeze commit | runner | EBC-013 | equivalent |
| 96 | config_record writes relative paths only (absolute_paths) | runner | EBC-015 | equivalent |
| 99 | the copied midigenesis answers --version --json | runner | EBC-012 | equivalent |
| 109 | same-version rebuild with different binary sha256 accepted by the runner | runner | EBC-009 | equivalent |
| 112 | a record of another commit is refused as wrong_build | runner | EBC-010 | equivalent |
| 114 | a configuration missing from the record is wrong_build | runner | EBC-011 | equivalent |
| 118 | live check on this repository (ok or pre_freeze) | live | EBC-014 | exact |

Equivalent rows: EBC-003/EBC-004 iterate hand-written copies of evidence.py RECORD_FIELDS and CONFIG_FIELDS (the old
file imported them). EBC-012/EBC-016/EBC-013: config_record and run_experiment.version_json ran in process; the
converted test runs the CLI's `--version --json` as a subprocess and checks what config_record reads from it (an
answer, a compiler, a Release build type, a sourceCommit that is not the planted freeze commit). EBC-015: the
absolute_paths rule is asserted by `build check configurations` refusing drive-letter, leading-slash and UNC paths
(absolute_path_in_record). EBC-009..011: check_evidence_build ran in process; it is migrated as `mg_evidence
preflight`, run on planted pipeline roots whose evidence-build record is a same-version rebuild, another commit, or
lacks the configuration (refusals start wrong_build).
