# Tasks: history verify --title never leaves out a broken newest revision (MG-4168)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/history-verify-title.md
**Tests**: required (AC-1..AC-3). CTest regex:
`^(evidence\.history_title|evidence\.history_prov|backlog\.cap_0484a\.ac01_revision_history_tamper_evident)$`
**Planted fault**: "the present filter": the test reproduces today's rule (rows = records whose own title is T) on each
planted store and requires that it says verified while the real command fails, so the test proves it would catch the
old code.

## Phase 1: Setup

- [x] T001 Register `evidence.history_title` (`mg_evidence_history_test title "${CMAKE_BINARY_DIR}/evidence/history_title"`) with the same properties as `evidence.history_prov` in tests/evidence/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Add `titleAnchors(store, title)` in tools/evidence/history.cpp: read `pointers/<title>.json` (`revision`, `prior`) and `trusted/<title>.json` (`revision`) with `mg::exper::readJson`; skip empty ids; keep the first source of an id named twice ("named by pointers/T.json revision" / "prior", "named by trusted/T.json revision"); list a title file that exists but is not a JSON object
- [x] T003 Add the safe-title check in tools/evidence/history.cpp (`historyCommands`, verify and prov lambdas): refuse "empty, over 200 bytes, containing `/`, `\`, `:` or a NUL byte, or `.` or `..`" with `EvidenceError(kExitUsage, "evidence.usage.argument", ...)` before any read (FR-008)

## Phase 3: User Story 1 - a broken newest revision fails the title's check (P1)

**Independent test**: `mg_evidence_history_test title` cases (a) pointer names an unreadable record, (b) pointer names
a record of title 002, (c) pointer names an id with no record, (d) prior has no record, (e) `pointers/001.json` is not
JSON: each verify run exits 5 and the row named by the id (or `pointers/001.json`) carries `unreadable`+`anchor`,
`title_mismatch`, `anchor_missing`, `anchor_missing`, `anchor_unreadable`.

- [x] T004 [US1] In tools/evidence/history.cpp `verifyHistory`, with a title, build the row ids as the records of the title plus the anchor ids, in the map's id order; add the rows and problems of FR-002..FR-005 with the detail texts of the contract; leave intact rows unchanged; counts count every row (FR-010)
- [x] T005 [US1] Add mode `title` to tests/evidence/history/test_history.cpp: plant with the product RevisionStore (titles 001 and 002, a selection pointer and trusted file written by the store), then byte edits for cases (a)-(e); check exit 5, outcome failed, the store's bytes unchanged after every run (FR-009), the named row and problem code and the "named by" detail for each; planted fault "the present filter" prints `planted fault (the present filter): caught` when it would say verified in every case
- [x] T006 [US1] Case (f) in the same mode: unsafe titles `""`, `../001`, `a/b`, `a:b`, `.` exit 2 with `evidence.usage.argument` for both verify and prov (FR-008)

## Phase 4: User Story 2 - the export refuses the same cases (P1)

- [x] T007 [US2] In tests/evidence/history/test_history.cpp mode `title`, run `history prov --title 001 --out <work>/prov-<case>.json` for cases (a)-(e): exit 5, `evidence.validation.history`, the file does not exist; tools/evidence/history.cpp `provDocument` keeps its refusal before reading any row

## Phase 5: User Story 3 - whole histories as before (P2)

- [x] T008 [US3] In mode `title`, for the intact planted store compare verify and prov output with `--title 001` against the same output computed with the anchors ignored (the present filter's rows serialised the same way): byte-identical; the existing `tamper` and `prov` modes pass unchanged

## Phase 6: Polish

- [x] T009 Update the comment in tools/evidence/history.h (the title anchors and the new problem codes)
- [x] T010 Build `mg_evidence mg_evidence_history_test` (-j 5, build token), run `ctest -N` then the regex through the test token; commit

## Dependencies

T001-T003 first; T004 before T005-T008; US1 and US2 share the planted stores; T009-T010 last.

## Phase 7: Convergence

- [x] T011 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: evidence.history_title no. 5034 and evidence.history_prov no. 5033 Passed in the gate) Bring the feature's proof into the gate: give `evidence.history_title` (and `evidence.history_prov`, the MG-2082 prov mode SC-003 names) the gate scope, or register a tier_gate test running `mg_evidence_history_test title`, in tests/evidence/CMakeLists.txt or tests/gate_scope.cmake (today the `evidence.` prefix is `full`, so gate 2 ran neither), per FR-001..FR-010 and SC-001..SC-003 (partial)
- [x] T012 (the same log, evidence.history_title no. 5034 Passed; the texts and counts are checked at test_history.cpp:336-365) tests/evidence/history/test_history.cpp mode `title`: check the refusal texts the person reads ("--title is not a plain title name", "does not verify (N broken revisions); nothing exported") and `counts` (revisions, intact, broken) on a planted case, per FR-006, FR-008 and FR-010 (partial)

## Gate 4c review (2026-12-25)

- T011 and T012 open: no evidence.* test is in gate 4c test-product.log (evidence.history_title still full-only), and the title mode's refusal texts and counts are not checked (converge gaps).
