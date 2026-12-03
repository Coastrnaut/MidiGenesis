# Tasks: RP-153 Red team C16

**Input**: Design documents from `specs/rp-153-c16-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md, quickstart.md

Ordering rule: every blind task (T001-T008) completes before any unblind (US2) task reads C16 sources.

## Phase 1: Setup

- [X] T001 Create scratch dir `redteam-c16/` (session scratchpad) with search, screening and verify scripts (stdlib, `-I`), reading queries from specs/rp-153-c16-redteam/spec.md §Preregistered queries
- [X] T002 Confirm the 36 preregistered queries in specs/rp-153-c16-redteam/spec.md are fixed (no edits after the first call)

## Phase 2: Foundational (blind search)

- [X] T003 Run queries R1..R4 on Crossref (rows=10, offsets 0,10; OpenAlex answers 429 daily_budget) and DataCite arXiv (10 hits); record `source` per call; append each call to docs/lab/paper/lit/search-log-redteam-C16.jsonl as `{"ts","rp":"RP-153","reason","source","query","hits","screened"}`
- [X] T004 Screen every returned hit (title + abstract) into docs/lab/paper/lit/screening-redteam-C16.csv with `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in opposes|supports|mixed|irrelevant; "Unique per (work_key, reason)"; every exclude has a reason

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: verified opposing evidence and argument per reason, blind. **Independent test**: evidence entries with sha256, locator, quote < 15 words.

- [X] T005 [US1] Select candidate opposing/mixed works per reason; resolve identity in Crossref or DataCite (OpenAlex if budget allows) (scratch verify script)
- [X] T006 [US1] Download open-access PDFs to docs/pdf/ (arXiv via arxiv.org/pdf), record sha256 ("`cache_sha256` must equal sha256 of `pdf_path`")
- [X] T007 [US1] Read each locator in the text extract; record method, sample, numeric result, quote (< 15 words), direct (symbolic measurement only), music_domain, bearing, limitations (scratch evidence file)
- [X] T008 [US1] Write per-reason negation and opposing argument (why/because tests) from verified evidence only; compute base rates from the CSV

## Phase 4: User Story 2 - Audit of the paper's selection (P1, unblind; depends on T008)

**Goal**: per-reason audit, verdict and wording. **Independent test**: filled audit, verdict in stands|narrow|concede|drop.

- [X] T009 [US2] Read docs/lab/paper/lit/C16.json in full, lit/review-round2-*.json (C16 entries), lit/review-round3-C16.json if present, docs/lab/paper/argument-nodes/C16.md and the C16 section of docs/lab/paper/counterarguments.md
- [X] T010 [US2] Compare to the red-team corpus: missed contrary works, cherry-picked/overstated links, directness disputes, base-rate comment per reason
- [X] T011 [US2] Assign verdicts, proposed wording and must_answer per reason

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T012 [US3] Write claim_verdict, strongest_counterargument and proposed_claim_wording; assemble docs/lab/paper/lit/redteam-C16.json (indent=1, UTF-8, LF)

## Final Phase: Polish

- [X] T013 Run quickstart validation (specs/rp-153-c16-redteam/quickstart.md): JSON/JSONL/CSV parse, base-rate equality, sha256 recompute, quote length, write-set check via `git status --short`

## Dependencies

T001-T002 → T003 → T004 → US1 (T005-T008) → US2 (T009-T011) → US3 (T012) → T013. Strictly sequential at the blind/unblind boundary (T008 → T009).

## Parallel opportunities

Within T006 downloads and T005 identity lookups may run concurrently per work; no other parallelism (shared output files).

## Implementation strategy

MVP = US1 (blind opposing case). US2/US3 complete the deliverable; all three are required before handback.

## Phase 6: Convergence

- [X] T014 Remove the JukeDrummer directness dispute from C16-R2 audit in docs/lab/paper/lit/redteam-C16.json and apply the paper convention (music generation, audio included, is direct; perception studies and reviews are indirect) per FR-005 (contradicts)
- [X] T015 Record in each reason's base_rate_comment of docs/lab/paper/lit/redteam-C16.json which audit points overlap review-round3-C16 (dynamics control only joint in FIGARO; Makris 2022 rating-only) and which are new per FR-007 (partial)
