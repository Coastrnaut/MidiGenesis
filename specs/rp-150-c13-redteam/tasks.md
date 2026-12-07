# Tasks: RP-150 Red team C13

**Input**: Design documents from `specs/rp-150-c13-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md, quickstart.md

Ordering rule: every Phase 1 (blind) task completes before any Phase 2 (unblind, US2) task reads C13 sources.

## Phase 1: Setup

- [X] T001 Create scratch dir `redteam-c13/` (session scratchpad) with search, screening and verify scripts (stdlib, `-I`), reading queries from specs/rp-150-c13-redteam/spec.md §Preregistered queries
- [X] T002 Confirm the 36 preregistered queries in specs/rp-150-c13-redteam/spec.md are fixed (no edits after the first call)

## Phase 2: Foundational (blind search)

- [X] T003 Run OpenAlex queries R1..R4 (per_page=10, pages 1-2) and Crossref (X) queries (rows=15); append each call to docs/lab/paper/evidence/literature/search-log-redteam-C13.jsonl as `{"ts","rp":"RP-150","reason","source","query","hits","screened"}`
- [X] T004 Screen every returned hit (title + abstract) into docs/lab/paper/evidence/literature/screening-redteam-C13.csv with `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in opposes|supports|mixed|irrelevant; "Unique on (work_key, reason)"; every exclude has a reason

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: verified opposing evidence and argument per reason, blind. **Independent test**: evidence entries with sha256, locator, quote < 15 words.

- [X] T005 [US1] Select candidate opposing/mixed works per reason; resolve identity in OpenAlex plus Crossref or DataCite (scratch verify script)
- [X] T006 [US1] Download open-access PDFs to docs/pdf/ (arXiv via arxiv.org/pdf), record sha256 ("`cache_sha256` must equal sha256 of `pdf_path`")
- [X] T007 [US1] Read each locator in the text extract; record method, sample, numeric result, quote (< 15 words), direct, music_domain, bearing, limitations (scratch evidence file)
- [X] T008 [US1] Write per-reason negation and opposing argument (why/because tests) from verified evidence only; compute base rates from the CSV

## Phase 4: User Story 2 - Audit of the paper's selection (P1, unblind; depends on T008)

**Goal**: per-reason audit, verdict and wording. **Independent test**: filled audit, verdict in stands|narrow|concede|drop.

- [X] T009 [US2] Read docs/lab/paper/evidence/literature/C13.json in full, lit/review-round2-*.json (C13 entries), lit/review-round3-C13.json if present, docs/lab/paper/argument-nodes/C13.md and the C13 section of docs/lab/paper/counterarguments.md
- [X] T010 [US2] Compare to the red-team corpus: missed contrary works, cherry-picked/overstated links, directness disputes, base-rate comment per reason
- [X] T011 [US2] Assign verdicts, proposed wording and must_answer per reason

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T012 [US3] Write claim_verdict, strongest_counterargument and proposed_claim_wording; assemble docs/lab/paper/evidence/literature/redteam-C13.json (indent=1, UTF-8, LF)

## Final Phase: Polish

- [X] T013 Run quickstart validation (specs/rp-150-c13-redteam/quickstart.md): JSON/JSONL/CSV parse, base-rate equality, sha256 recompute, quote length, write-set check via `git status --short`

## Dependencies

T001-T002 → T003 → T004 → US1 (T005-T008) → US2 (T009-T011) → US3 (T012) → T013. Strictly sequential at the blind/unblind boundary (T008 → T009).

## Parallel opportunities

Within T006 downloads and T005 identity lookups may run concurrently per work; no other parallelism (shared output files).

## Implementation strategy

MVP = US1 (blind opposing case). US2/US3 complete the deliverable; all three are required before handback.

## Phase 6: Convergence

- [X] T014 Re-run the 36 preregistered queries on OpenAlex works search (per_page 10, pages 1-2) after the key budget resets, log them to docs/lab/paper/evidence/literature/search-log-redteam-C13.jsonl, screen new hits into screening-redteam-C13.csv and update base_rate in redteam-C13.json per plan: Primary Dependencies (OpenAlex) and T003 (partial; blocked until the daily budget resets at midnight UTC). Rerun 2 (2026-12-04, shared oa.py client, 72 calls, 0 errors; log specs/rp-150-c13-redteam/openalex-rerun-2026-12-04.jsonl): 42/72 id lists identical to the 00:11Z run, 10 new rows screened (R1 +1, R3 +7, R4 +2), no new opposing row, verdicts unchanged

## Phase 7: Convergence (review-round5-C13)

- [X] T015 Confirm the redteam_answer_check of review-round5-C13: every RT1/RT2/RT3/RT4/CL item keeps an answer type, superseded replies (RT1-03, RT1-05, RT2-05, RT4-01, RT4-08) are annotated, and no new red team is needed (no reason replaced) per review-round5-C13 redteam_answer_check and closure (partial)
