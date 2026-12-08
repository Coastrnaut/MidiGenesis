old: tests/r6/evidence_build/test_evidence_build_after_products.py assertions: 28 new: tests/r6/evidence_build/evidence_build.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change)

Counting rule as in map-test_evidence_build_record.md. Subject: `mg_evidence build check after-products` and
`mg_evidence build freeze --check-only` as subprocesses; `evidence.py build-freeze --rehearse` and the non-check-only
forms stay retained-script subprocesses (evidence.py still owns them).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 47 | no record -> pre_freeze | products | EBA-001 | exact |
| 49 | all predecessors and preconditions ancestors -> ok | products | EBA-002 | exact |
| 58 | the Nth of N predecessors with a non-ancestor revision is named | products | EBA-003 | exact |
| 62 | a predecessor without source_revision | products | EBA-004 | exact |
| 66 | MG-890 missing from the ledger | products | EBA-005 | exact |
| 69 | MG-890 pending | products | EBA-006 | exact |
| 73 | record checked list differs | products | EBA-007 | exact |
| 77 | not_applicable without a revision is accepted | products | EBA-008 | exact |
| 82 | check-only: every open predecessor listed | freeze | EBA-009 | exact |
| 85 | check-only: MG-891 absent from the ledger | freeze | EBA-010 | exact |
| 90 | check-only: preconditions record missing | freeze | EBA-011 | exact |
| 93 | check-only: undecided tempo branch named | freeze | EBA-012 | exact |
| 97 | check-only: a commit off main is refused | freeze | EBA-013 | exact |
| 100 | check-only: all preconditions met | freeze | EBA-014 | exact |
| 101 | check-only lists every checked id | freeze | EBA-015 | exact |
| 103 | check-only builds and writes nothing | freeze | EBA-016 | exact |
| 105 | unknown --commit is a usage error (exit 2) | freeze | EBA-017 | exact |
| 110 | rehearsal on a planted root without presets -> build_failed naming release: configure | rehearse | EBA-018 | exact |
| 112 | rehearsal still reports the preconditions | rehearse | EBA-019 | exact |
| 115 | rehearsal writes no record | rehearse | EBA-020 | exact |
| 117 | rehearsal writes only under out/r6-evidence-rehearsal/ | rehearse | EBA-021 | exact |
| 119 | the configure log is kept, no src copy | rehearse | EBA-022 | exact |
| 124 | a failed rehearsal still writes rehearsal.json with the configurations that built | rehearse | EBA-023 | exact |
| 127 | --rehearse with --check-only is a usage error (exit 2) | rehearse | EBA-024 | exact |
| 129 | --rehearse --rebuild without a built release configuration is a usage error | rehearse | EBA-025 | exact |
| 130 | no record after the refused runs either | rehearse | EBA-026 | exact |
| 136 | no reference to the sealed holdout folder or its backup | scan | EBA-027 | equivalent |
| 140 | live check on this repository (ok or pre_freeze) | live | EBA-028 | exact |

Equivalent row: EBA-027: the old scan read evidence.py and this test folder; the converted scan reads evidence.py,
the migrated freeze and build-check sources of the mg_evidence tool folder (freeze.cpp, build_record.cpp,
build_commands.cpp), tests/r6/evidence_build and tests/r6/hb; the needles are built from split string pieces (FR-012).
