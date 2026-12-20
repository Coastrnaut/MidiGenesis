# Tasks: tamper-evident revision history check and PROV export (MG-2082)

**Input**: specs/2082-mg-2082-evidence-checks-mg-evidence-system-create (spec, plan, data-model, contracts/cli.md)
**Tests**: requested (FR-006, SC-001..SC-003).

## Phase 1: Setup

- [ ] T001 Add `history.cpp` to mg_evidence_lib in tools/evidence/CMakeLists.txt and register `historyCommands()` in tools/evidence/commands.cpp

## Phase 2: Foundational

- [ ] T002 Implement the per-record check in tools/evidence/history.cpp: parse `revisions/<file>.json` (`unreadable` if not a JSON object); `id` must equal the file stem and `digestOf(record without id)` (`digest_mismatch`); an original has no parent and any other kind names one (`lineage_invalid`); for status `verified` both pair artifacts under `artifacts/` hash to their names (`artifact_changed`)

## Phase 3: User Story 1 - verify a whole history (P1)

**Goal**: every revision intact only when it and its whole ancestry pass.
**Independent Test**: backlog.cap_0484a.ac01_revision_history_tamper_evident.

- [ ] T003 [US1] Ancestry walk in tools/evidence/history.cpp: `parent_missing`, `parent_title_mismatch`, `ancestor_broken` (detail names the first broken ancestor), `cycle`; result `mg.evidence.history_verify/1` with revisions in file-name order, counts, outcome; `--title NNN` filter; exit 5 `evidence.validation.history` when failed, 3 `evidence.io.store` when the store is not a folder
- [ ] T004 [US1] Planted driver tests/evidence/history/test_history.cpp mode `tamper`: plant titles 001 (original, step, final) and 002 with `mg::rev::RevisionStore`; intact verify; in-place body edit of the step (step `digest_mismatch`, final `ancestor_broken`); renamed edit (final `parent_missing`, renamed step intact); artifact edit (`artifact_changed` and descendants `ancestor_broken`); `--title 001` lists only 001; a hand-written check that a parent-id-only verifier would accept the in-place edit (FR-006)

## Phase 4: User Story 2 - PROV export (P2)

**Goal**: a verified title exports as deterministic PROV-JSON; a broken one is refused.
**Independent Test**: evidence.history_prov.

- [ ] T005 [US2] `history prov --store DIR --title NNN [--out FILE]` in tools/evidence/history.cpp: refuse (exit 5) an empty or broken title before writing; emit `prefix`, `entity`, `wasDerivedFrom` (`prov:Revision`), `hadMember` with deterministic `_:dN`/`_:mN` ids; `--out` atomic write
- [ ] T006 [US2] Driver mode `prov` in tests/evidence/history/test_history.cpp: member names only from the PROV-JSON set, 3 revision entities plus artifacts, 2 derivations with the right generated/used entities, one hadMember per (revision, artifact), byte-identical twice, `--out` equals the result, tampered store refused with no file

## Phase 5: Polish

- [ ] T007 Register `backlog.cap_0484a.ac01_revision_history_tamper_evident` and `evidence.history_prov` in tests/evidence/CMakeLists.txt (exit-code tests) and add dropped-list rows if the core filter drops them
- [ ] T008 Regenerate the interface index (new commands and schema) and run governance.interface_index and governance.r6_test_honesty
- [ ] T009 Build mg_evidence and the driver; run the targeted tests

## Dependencies

T001 → T002 → T003 → T004; T003 → T005 → T006; T007 after T004 and T006; T008, T009 last.

## Parallel Example

T004 and T005 touch different files and can proceed together once T003 is done.

## Implementation Strategy

MVP is US1 (the tamper-evident verification); US2 adds the export on top of it.
