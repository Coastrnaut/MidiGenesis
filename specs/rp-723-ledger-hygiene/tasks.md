---
description: "Tasks for RP-723 ledger hygiene (RP-723, RP-591, RP-388, RP-485, RP-385)"
---

# Tasks: Research ledger and records hygiene

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/documents.md, quickstart.md
**Tests**: reading checks in quickstart.md (no code tests; doc-only feature)

## Phase 1: Setup

- [X] T001 Record the starting commit 130dbf97c and the forbidden-path list for the final check in specs/rp-723-ledger-hygiene/status.md (all items)

## Phase 2: Foundational

- [X] T002 Count every top-level key and every item key in docs/lab/paper/ledger.json, read only, and note the record shapes and status words for the schema (RP-723, RP-591)

## Phase 3: User Story 1, written ledger schema (P1)

**Goal**: a reader can check any ledger record against one document. **Independent test**: quickstart step 1.

- [X] T003 [US1] Write current shape (top-level keys, item keys by shape, status words, finding triple and locator legend) in docs/lab/paper/rules/RP-723-ledger-schema.md (RP-723 i10516, RP-591)
- [X] T004 [US1] Write the proposed next version (fixed status words, spec_commit, closed_by with file sha256, MG links, v1 kept) in docs/lab/paper/rules/RP-723-ledger-schema.md (RP-723 i10516, RP-485 i42854)
- [X] T005 [US1] Write the read-only checks, each with a planted bad copy, and the `source: RP-NNN` note form in docs/lab/paper/rules/RP-723-ledger-schema.md (RP-723 i10517, i10518)
- [X] T006 [US1] Write the open owner decision (count, home, profile) with options and recommendation, and the pointer to the spec-folder retirement rule, in docs/lab/paper/rules/RP-723-ledger-schema.md (RP-723 i43955, NA-0158, i13020)
- [X] T007 [US1] Write the nine fixed research checklist items in docs/lab/paper/rules/RP-723-ledger-schema.md (RP-723 i10519)
- [X] T008 [US1] Write the ledger-writing rules (done reads as done, full titles, acceptance that tests something) in docs/lab/paper/rules/RP-723-ledger-schema.md (RP-591 i22263, i22274, i22279; RP-485 i41760)

## Phase 4: User Story 2, register and screening conventions (P2)

**Goal**: one written convention per record finding. **Independent test**: each RP-388/RP-591/RP-385 record finding maps to a section.

- [X] T009 [P] [US2] Write work keys (one key per work across claims) and duplicate contrary sources per scope in docs/lab/paper/rules/RP-388-register-conventions.md (RP-591 i22313, RP-388 i41802)
- [X] T010 [P] [US2] Write review_status codes ("reviewed", "accepted-as-contrary", "awaiting-re-review", "unreviewed"; no truncation) and answer codes a-d with the two resolved cases in docs/lab/paper/rules/RP-388-register-conventions.md (RP-388 i7658, RP-591 i22341)
- [X] T011 [US2] Write screening supersedes link, directness agreement and validation-report reasons in docs/lab/paper/rules/RP-388-register-conventions.md (RP-388 i41903, i41904, i42412, c96)
- [X] T012 [US2] Write internal evidence for project experiments (X7) in docs/lab/paper/rules/RP-388-register-conventions.md (RP-385)
- [X] T013 [US2] Write what the builder flags (dropped counted links, verdict_proposed) and the wording-proposal check in docs/lab/paper/rules/RP-388-register-conventions.md (RP-591 i22323, i22513, i22503)

## Phase 5: User Story 3, correction practice (P2)

**Goal**: a written correction rule with a spot check. **Independent test**: quickstart step 3 and five spot-check rows.

- [X] T014 [US3] Write docs/lab/paper/rules/RP-485-record-correction.md: numbered rules with Why and From covering all ten RP-485 findings, checklist items, prompt guidance (RP-485)
- [X] T015 [US3] Add the "Dated corrections" section with the reproduction-rules line 75 correction to docs/lab/paper/rules/RP-485-record-correction.md (RP-485 i44250)
- [X] T016 [US3] Run the five-record spot check named in plan.md and record results in specs/rp-723-ledger-hygiene/status.md (RP-485)

## Phase 6: User Story 4, engineering asks and status (P3)

- [X] T017 [US4] Write engineering asks (item, what, where, acceptance with a planted failing input) in specs/rp-723-ledger-hygiene/status.md (RP-723, RP-591, RP-388, RP-385)
- [X] T018 [US4] Write proposed ledger text fixes for RP-094..097, RP-105, RP-132, RP-135 in specs/rp-723-ledger-hygiene/status.md (RP-591)
- [X] T019 [US4] Write the 32-row finding map, proposed status per item, owner questions and evidence per FR in specs/rp-723-ledger-hygiene/status.md (all items)

## Phase 7: Polish

- [X] T020 Run quickstart steps 1-5 and the forbidden-path check; record results in specs/rp-723-ledger-hygiene/status.md (all items)

## Dependencies

T001-T002 first; US1, US2, US3 independent after that (T009/T010 parallel); US4 after US1-US3; T020 last.

## Implementation strategy

US1 first (schema is the base of the asks), then US2 and US3, then the status file. Commit after each phase.
