# Tasks: MG-3686 title-anchored briefs and per-parent provenance records

**Input**: spec.md, plan.md, contracts/provenance.md and quickstart.md, all in this folder.
**Tests**: included, as asked for by SC-001..004.

## Phase 1: Setup

- [x] T001 Register the test `core.factory_provenance` (program factory_provenance_check) in tests/core/CMakeLists.txt, beside core.factory_reprove. Its source is tests/core_standalone/factory_provenance_check.cpp.

## Phase 2: Foundational (the record module)

- [x] T002 Declare the record API in include/midigenesis/orchestration/factory_provenance.h:
  - ForwardInput;
  - buildForward;
  - buildStep;
  - checkRecord, which gives ok, provenance_changed, provenance_mismatch or provenance_chain;
  - buildHistorical;
  - seal, the sha256 of the record's dump without the `sha256` field.
- [x] T003 Implement the module in src/orchestration/factory_provenance.cpp:
  - Every value that cannot be read is "unknown" and is listed in `unknown`.
  - The record holds the flags anchor_mismatch and reply_mismatch.
  - The historical transform is music_b_submission_installed_unchanged only when the submission's sha256 equals the V2 chart's sha256.
  - The fixed makers statement is written into the historical record.
  - Holdout paths are refused.
  - The output is deterministic.

## Phase 3: User Story 1, a factory reply becomes a parent with provenance (P1)

**Independent test**: post a reply for an anchored cell, and check the record against the attempt.

- [x] T004 [US1] Add `std::optional<Anchor> anchor` to Cell in include/midigenesis/ai/factory.h, and parse the optional `anchor` {title, chart_sha256?, midi_sha256?} in src/ai/factory/factory_spec.cpp parsePool. A malformed anchor is refused with factory.pool.
- [x] T005 [US1] Carry the anchor unchanged in the run's attempt record, in src/ai/factory/factory_run.cpp. The record is unchanged when there is no anchor.
- [x] T006 [US1] In src/orchestration/factory_post.cpp postReply, after the attempt's files are written:
  - read the runner record beside the reply, and the run pin (run.json) when there is one;
  - write attempt-N/provenance.json;
  - register it as a `step` event named `provenance`.

  Attempt 1 is cohort `factory`. A later attempt (join, repair, hand or rebuild) is cohort `step`: its
  parent_record_sha256 is the parent attempt's provenance.json seal, or `unknown` when the parent attempt has no record
  (US1-4).

  post.json and computeAttempt stay unchanged.
- [x] T007 [US1] Add `factory provenance check|step|historical` to src/cli/factory_post_cli.cpp, with exit codes 0, 5, 2 and 3 as in the contract.
- [x] T008 [P] [US1] In tests/core_standalone/factory_provenance_check.cpp, cover:
  - a forward record built from a synthetic attempt, with a runner record;
  - a hand reply, where every field is unknown;
  - the seal;
  - a step chain, including a broken chain;
  - the anchor, including an anchor mismatch;
  - one changed chart byte, which gives provenance_mismatch.

## Phase 4: User Story 2, accept and the reprover refuse unrecorded parents (P1)

**Independent test**: planted contracts and re-proof items for each class and code.

- [x] T009 [US2] In src/orchestration/factory_reprove.cpp:
  - quarantine an item that names a parent_chart but has no parent_provenance, or whose record does not credit that chart, with reprove.parent_provenance;
  - quarantine an attempt whose own provenance.json disagrees with the re-run, with reprove.provenance_mismatch;
  - report `provenance: absent` for an attempt with no record, without quarantining it.
- [x] T010 [US2] In scripts/experiments/review/accept.py, classify the parent as historical, forward, legacy_step_record or missing; add `--require-provenance`; refuse provenance_mismatch always, and provenance_missing for the factory cohort or under the flag. The forward check calls `midigenesis factory provenance check`, so accept.py does no hashing of its own.
- [x] T011 [P] [US2] Add planted cases to scripts/experiments/review/tests/accept_test.py:
  - historical;
  - forward ok;
  - forward mismatch;
  - legacy step id;
  - missing with no flag, which reports missing and gives the same verdict;
  - missing with the flag;
  - factory cohort missing.
- [x] T012 [P] [US2] Add the two quarantine cases and the absent case to tests/core_standalone/factory_reprove_check.cpp.

## Phase 5: User Story 3, the historical V1->V2 record (P2)

**Independent test**: a synthetic four-title inventory.

- [x] T013 [US3] Cover the historical record in factory_provenance_check.cpp, with four synthetic titles:
  - a matched submission;
  - a submission that differs from V2;
  - a missing V1 file;
  - a title with neither.

  Also check the header counts, two builds being byte-identical, and a holdout row being refused.

## Phase 6: Polish

- [x] T014 Document the three subcommands in docs/cli/README.md.
- [x] T015 Build, then run the targeted tests:
  - core.factory_provenance;
  - core.factory_reprove;
  - cli.factory_post;
  - cli.factory_reprove;
  - core.factory_run;
  - the accept tests;
  - governance.r7_thin_wrappers;
  - agent-ninja-product, because tests/ and CMake change.

  No golden or score fixture may change (SC-004).

## Dependencies

- T001 comes first, then T002 and T003. Phase 3 comes before Phase 4: accept needs the CLI from T007. Phase 5 needs
  only T003.
- T008, T011 and T012 can be written in parallel once their APIs exist.
- MVP: Phases 1-3.

## Phase 7: Convergence

- [x] T016 Add `--historical FILE` to scripts/experiments/review/accept.py. With an O parent, the provenance section carries that title's entry from the mg.provenance.historical/1 record (matched by the contract title; `not_listed` when absent). Add the case to accept_test.py, per US2/AC5 (partial).
- [x] T017 Add parsePool anchor cases (a valid anchor carried into Cell.anchor; a malformed anchor refused with factory.pool) to a core factory test, per FR-001 (partial).
