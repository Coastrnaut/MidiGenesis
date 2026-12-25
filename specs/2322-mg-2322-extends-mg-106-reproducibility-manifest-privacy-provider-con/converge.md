# Outside converge: MG-2322

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **gaps** (one open record task; every FR and SC is reached and tested)

Product chains at 8d6b3e0d23:
- Audit save (every provider session): src/qt/auditstore.cpp:69 -> `ai::auditToJson` (src/ai/consent/audit.cpp:278
  `model_support` beside `capability_fingerprints`, built at :317 by `modelSupportRecord`, src/ai/provider/model_support.cpp).
- Manifest: studio export src/gui/mainwindow.cpp:2559, CLI album export src/cli/studio/studio_album_export.cpp:384 and
  CLI reproduce src/cli/studio/studio_reproduce.cpp:349 -> `ws::recordedPlanOf` (src/workspace/lineage_check.cpp:206 ->
  `supportOf` :169) -> `addSeedAndPlanRecords` (src/export/package.cpp:990, `model["support"]` only when set, :1010).
- `midigenesis reproduce` answers: tests/cli/reproduce_answers.cmake on the real exported bundle; docs/cli/README.md:2769-2773.

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 support record per provider and model | auditstore.cpp:69 -> audit.cpp:317 | backlog.r8_049.ac01 (tier_gate, Passed) | n/a | met |
| FR-002 declared/assumed/unknown rules | model_support.cpp | backlog.r8_049.ac01 (Passed) | n/a | met |
| FR-003 observed only from real completed calls | model_support.cpp `observationOf`, lineage_check.cpp:169 | backlog.r8_049.ac01 (Passed) | n/a | met |
| FR-004 mock never observed | model_support.cpp | backlog.r8_049.ac01 (Passed) | n/a | met |
| FR-005 conflict shown, nothing sent or changed | model_support.cpp | backlog.r8_049.ac01 (Passed) | n/a | met |
| FR-006 beside fingerprints, fingerprint unchanged | audit.cpp:278 | backlog.r8_049.ac01, core.r6_audit_fields (Passed) | n/a | met |
| FR-007 manifest support only with readable call, else byte-identical | package.cpp:1010 via mainwindow.cpp:2559 / studio_album_export.cpp:384 | backlog.r8_049.ac01 (Passed) | n/a | met |
| FR-008 old records read without support | lineage_check.cpp:206 (only when auditId set) | backlog.r8_049.ac01 (Passed) | n/a | met |
| FR-009 no prompt/host/path/credential; no provider contact | model_support.cpp built from audit rows only | backlog.r8_049.ac01 (Passed) | n/a | met |
| FR-010 five reproduce answers with exit codes | CLI `midigenesis reproduce` (studio_reproduce.cpp) | backlog.r8_049.ac02 (tier_gate, Passed), cli.reproduce (Passed) | exit codes 0/3/4/5 asserted | met |
| FR-011 docs name both levels; help unchanged | docs/cli/README.md:2769-2773 | backlog.r8_049.ac02 reads DOCS (reproduce_answers.cmake:86) (Passed) | "Two levels of reproduction" checked | met |
| SC-001..SC-003, SC-005 | as FR-001..FR-009 | backlog.r8_049.ac01 (Passed) | n/a | met |
| SC-004 5 of 5 answers | as FR-010 | backlog.r8_049.ac02 (Passed) | n/a | met |
| T013 interface index for `mg.model_support/1` | index holds it (tests/resources/generated/reference/interfaces/interface-index.json:6158) | governance.interface_index (generated-staleness;tier_fast;tier_gate, Passed) | n/a | met in fact (box left as found) |
| T014 plan Results | plan.md has no Results section | n/a | n/a | gap: open record task (low) |

Gaps: 1 (T014 plan Results not filled). No money, privacy or lost-work gap.
