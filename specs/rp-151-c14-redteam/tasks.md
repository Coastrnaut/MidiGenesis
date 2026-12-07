# Tasks: RP-151 Red team C14

**Input**: Design documents from `specs/rp-150-c14-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md, quickstart.md

Ordering rule: every Phase 1 (blind) task completes before any Phase 2 (unblind, US2) task reads C14 sources.

## Phase 1: Setup

- [X] T001 Create scratch dir `redteam-c14/` (session scratchpad) with search, screening and verify scripts (stdlib, `-I`), reading queries from specs/rp-150-c14-redteam/spec.md §Preregistered queries
- [X] T002 Confirm the 36 preregistered queries in specs/rp-150-c14-redteam/spec.md are fixed (no edits after the first call)

## Phase 2: Foundational (blind search)

- [X] T003 Run queries R1..R4 on OpenAlex (per_page=10, pages 1-2), falling back to Crossref (rows=10, offsets 0,10) on HTTP 429 or budget errors, plus Crossref runs for (X) queries; record `source` per call; append each call to docs/lab/paper/evidence/literature/search-log-redteam-C14.jsonl as `{"ts","rp":"RP-151","reason","source","query","hits","screened"}` (OpenAlex rerun 2026-12-04: all preregistered queries rerun unchanged, logged in openalex-rerun-2026-12-04.jsonl in this spec folder; low overlap with the Crossref set; the 654 new hits were stance-coded on 2026-12-04 (T015), Crossref base_rate kept, verdicts unchanged; see redteam JSON)
- [X] T004 Screen every returned hit (title + abstract) into docs/lab/paper/evidence/literature/screening-redteam-C14.csv with `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in opposes|supports|mixed|irrelevant; "Unique on (work_key, reason)"; every exclude has a reason

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: verified opposing evidence and argument per reason, blind. **Independent test**: evidence entries with sha256, locator, quote < 15 words.

- [X] T005 [US1] Select candidate opposing/mixed works per reason; resolve identity in OpenAlex plus Crossref or DataCite (scratch verify script)
- [X] T006 [US1] Download open-access PDFs to docs/pdf/ (arXiv via arxiv.org/pdf), record sha256 ("`cache_sha256` must equal sha256 of `pdf_path`")
- [X] T007 [US1] Read each locator in the text extract; record method, sample, numeric result, quote (< 15 words), direct, music_domain, bearing, limitations (scratch evidence file)
- [X] T008 [US1] Write per-reason negation and opposing argument (why/because tests) from verified evidence only; compute base rates from the CSV

## Phase 4: User Story 2 - Audit of the paper's selection (P1, unblind; depends on T008)

**Goal**: per-reason audit, verdict and wording. **Independent test**: filled audit, verdict in stands|narrow|concede|drop.

- [X] T009 [US2] Read docs/lab/paper/evidence/literature/C14.json in full, lit/review-round2-*.json (C14 entries), lit/review-round3-C14.json if present, docs/lab/paper/argument-nodes/C14.md and the C14 section of docs/lab/paper/counterarguments.md
- [X] T010 [US2] Compare to the red-team corpus: missed contrary works, cherry-picked/overstated links, directness disputes, base-rate comment per reason
- [X] T011 [US2] Assign verdicts, proposed wording and must_answer per reason

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T012 [US3] Write claim_verdict, strongest_counterargument and proposed_claim_wording; assemble docs/lab/paper/evidence/literature/redteam-C14.json (indent=1, UTF-8, LF)

## Final Phase: Polish

- [X] T013 Run quickstart validation (specs/rp-150-c14-redteam/quickstart.md): JSON/JSONL/CSV parse, base-rate equality, sha256 recompute, quote length, write-set check via `git status --short`

## Dependencies

T001-T002 → T003 → T004 → US1 (T005-T008) → US2 (T009-T011) → US3 (T012) → T013. Strictly sequential at the blind/unblind boundary (T008 → T009).

## Parallel opportunities

Within T006 downloads and T005 identity lookups may run concurrently per work; no other parallelism (shared output files).

## Implementation strategy

MVP = US1 (blind opposing case). US2/US3 complete the deliverable; all three are required before handback.

## Phase 6: Convergence

- [X] T014 Add an explicit statement to C14-R3 and C14-R4 in docs/lab/paper/evidence/literature/redteam-C14.json that only one verified opposing/mixed work was found (with the unverified leads named) per SC-003 (partial)
- [X] T015 Stance-code the OpenAlex rerun works of 2026-12-04 not in the Crossref screening (opposes/supports/mixed/irrelevant, directness) from title and abstract; append rows to docs/lab/paper/evidence/literature/screening-redteam-C14.csv and the rerun plus lookup calls to search-log-redteam-C14.jsonl; add base_rate_openalex_only_2026_12_04 to redteam-C14.json (done 2026-12-04: 654 rows, 35 overlap, 86 log lines; opposing share R1 7/161 -> 15/170, R2 22/171 -> 19/167, R3 2/187 -> 0/174, R4 0/190 -> 2/178 (both indirect or rank-aggregation, not dominance); verdicts unchanged)
- [x] T016 Read the open-access full texts of the two abstract-coded R4 opposing works from the 2026-12-04 OpenAlex rerun and decide whether either contradicts the R4 sc003_statement (done 2026-12-04: W3081168987 ZMII read as the author accepted manuscript, sha256 885bfeb9..., recoded mixed/indirect, unknowns encoded as incomparability, not a contrary entry; W2167193190 abstract only, publisher bot check; R4 OpenAlex opposes 2/178 -> 1/178; sc003_statement qualified, RT4-09 added in C14.json; R2 opposing works within R2's concession at abstract level; verdicts unchanged)
