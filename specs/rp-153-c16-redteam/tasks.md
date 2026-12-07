# Tasks: RP-153 Red team C16

**Input**: Design documents from `specs/rp-153-c16-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md, quickstart.md

Ordering rule: every blind task (T001-T008) completes before any unblind (US2) task reads C16 sources.

## Phase 1: Setup

- [X] T001 Create scratch dir `redteam-c16/` (session scratchpad) with search, screening and verify scripts (stdlib, `-I`), reading queries from specs/rp-153-c16-redteam/spec.md §Preregistered queries
- [X] T002 Confirm the 36 preregistered queries in specs/rp-153-c16-redteam/spec.md are fixed (no edits after the first call)

## Phase 2: Foundational (blind search)

- [X] T003 Run queries R1..R4 on Crossref (rows=10, offsets 0,10; OpenAlex answers 429 daily_budget) and DataCite arXiv (10 hits); record `source` per call; append each call to docs/lab/paper/evidence/literature/search-log-redteam-C16.jsonl as `{"ts","rp":"RP-153","reason","source","query","hits","screened"}`
- [X] T004 Screen every returned hit (title + abstract) into docs/lab/paper/evidence/literature/screening-redteam-C16.csv with `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in opposes|supports|mixed|irrelevant; "Unique per (work_key, reason)"; every exclude has a reason

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: verified opposing evidence and argument per reason, blind. **Independent test**: evidence entries with sha256, locator, quote < 15 words.

- [X] T005 [US1] Select candidate opposing/mixed works per reason; resolve identity in Crossref or DataCite (OpenAlex if budget allows) (scratch verify script)
- [X] T006 [US1] Download open-access PDFs to docs/pdf/ (arXiv via arxiv.org/pdf), record sha256 ("`cache_sha256` must equal sha256 of `pdf_path`")
- [X] T007 [US1] Read each locator in the text extract; record method, sample, numeric result, quote (< 15 words), direct (symbolic measurement only), music_domain, bearing, limitations (scratch evidence file)
- [X] T008 [US1] Write per-reason negation and opposing argument (why/because tests) from verified evidence only; compute base rates from the CSV

## Phase 4: User Story 2 - Audit of the paper's selection (P1, unblind; depends on T008)

**Goal**: per-reason audit, verdict and wording. **Independent test**: filled audit, verdict in stands|narrow|concede|drop.

- [X] T009 [US2] Read docs/lab/paper/evidence/literature/C16.json in full, lit/review-round2-*.json (C16 entries), lit/review-round3-C16.json if present, docs/lab/paper/argument-nodes/C16.md and the C16 section of docs/lab/paper/counterarguments.md
- [X] T010 [US2] Compare to the red-team corpus: missed contrary works, cherry-picked/overstated links, directness disputes, base-rate comment per reason
- [X] T011 [US2] Assign verdicts, proposed wording and must_answer per reason

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T012 [US3] Write claim_verdict, strongest_counterargument and proposed_claim_wording; assemble docs/lab/paper/evidence/literature/redteam-C16.json (indent=1, UTF-8, LF)

## Final Phase: Polish

- [X] T013 Run quickstart validation (specs/rp-153-c16-redteam/quickstart.md): JSON/JSONL/CSV parse, base-rate equality, sha256 recompute, quote length, write-set check via `git status --short`

## Dependencies

T001-T002 → T003 → T004 → US1 (T005-T008) → US2 (T009-T011) → US3 (T012) → T013. Strictly sequential at the blind/unblind boundary (T008 → T009).

## Parallel opportunities

Within T006 downloads and T005 identity lookups may run concurrently per work; no other parallelism (shared output files).

## Implementation strategy

MVP = US1 (blind opposing case). US2/US3 complete the deliverable; all three are required before handback.

## Phase 6: Convergence

- [X] T014 Remove the JukeDrummer directness dispute from C16-R2 audit in docs/lab/paper/evidence/literature/redteam-C16.json and apply the paper convention (music generation, audio included, is direct; perception studies and reviews are indirect) per FR-005 (contradicts)
- [X] T015 Record in each reason's base_rate_comment of docs/lab/paper/evidence/literature/redteam-C16.json which audit points overlap review-round3-C16 (dynamics control only joint in FIGARO; Makris 2022 rating-only) and which are new per FR-007 (partial)

## Phase 7: Convergence

- [X] T016 Write the blind negation of the replaced C16-R2 (revised_text in lit/C16.json; inputs: claim_text, revised_claim, R2 text/revised_text, scope.md only) and >= 10 preregistered R2 queries into specs/rp-153-c16-redteam/r2-supplement.md before the first R2 query is run per FR-001, FR-002, US1/AC1 (partial)
- [X] T017 Run every preregistered R2 query (OpenAlex primary; Crossref, DataCite, arXiv API or Europe PMC when OpenAlex returns 429, recorded in the log), log each call to the NEW file docs/lab/paper/evidence/literature/search-log-redteam-C16-R2.jsonl, screen the top 15 hits per query into the NEW docs/lab/paper/evidence/literature/screening-redteam-C16-R2.csv and compute the R2 base rate per FR-003, FR-004, FR-006, SC-001, SC-002 (partial)
- [X] T018 Verify each included R2 work (identity, OA PDF in docs/pdf with sha256, locator read, numbers, quote < 15 words, direct, music_domain) and draft the R2 opposing argument with a timestamp before reading any C16-R2 links per FR-005, SC-003, US1 (partial)
- [X] T019 Unblind: read the C16-R2 links, contrary entries, notes, argument_note, the C16 node, review files and first-round redteam-C16.json; audit the R2 selection and give a verdict, proposed wording, must_answer and a claim-level comment per FR-007, SC-004, US2 (partial)
- [X] T020 Write the NEW docs/lab/paper/evidence/literature/redteam-C16-R2.json (R2 only plus claim-level comment; indent=1, UTF-8, LF), validate JSON/JSONL/CSV parsing, quote lengths and sha256, and confirm that no first-round file changed per FR-008, FR-009, SC-005 (partial)
