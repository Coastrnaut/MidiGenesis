# Tasks: RP-155 Red team C18

**Input**: Design documents from `specs/rp-155-c18-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md, quickstart.md

Paths below are relative to the worktree root `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` unless absolute.
Scratch: `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c18/`.

## Phase 1: Setup

- [X] T001 Record the OpenAlex 429 `daily_budget` probe and the Crossref + DataCite deviation in specs/rp-155-c18-redteam/research.md
- [X] T002 Write the scratch search runner (Crossref rows=10 offsets 0/10, DataCite page[size]=15; User-Agent `MidiGenesis-research/0.1`; ~1 req/s) in the scratch dir `redteam-c18/search.py`

## Phase 2: Foundational (blocking)

- [X] T003 Run all 36 preregistered queries from specs/rp-155-c18-redteam/spec.md on Crossref and DataCite; append one SearchCall per page to docs/lab/paper/evidence/literature/search-log-redteam-C18.jsonl with `{"ts","rp":"RP-155","reason","source","query","hits","screened","note"}`
- [X] T004 Screen every returned hit (dedup on work_key within a reason) into docs/lab/paper/evidence/literature/screening-redteam-C18.csv with header `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in opposes|supports|mixed|irrelevant; every exclude has a reason

## Phase 3: User Story 1 - Blind opposing case per reason (P1)

**Goal**: verified evidence and the strongest opposing argument per reason, before unblinding.
**Independent test**: quickstart steps 2-4 pass for the search log, the CSV and the evidence entries.

- [X] T005 [P] [US1] R1: identify inclusion candidates (album/producer effect, timbre-similarity ceiling, MIDI program vs timbre), download OA PDFs to C:/GIT/MidiGenesis/docs/pdf, record sha256, read locators, draft evidence entries in scratch `redteam-c18/evidence.json`
- [X] T006 [P] [US1] R2: same for pattern-discovery accuracy, annotator agreement, tune-family error, large-scale structure/leitmotif perception null results
- [X] T007 [P] [US1] R3: same for order-sensitivity in playlist models, shuffle listening, position/popularity confounds, arc disagreement
- [X] T008 [P] [US1] R4: same for similarity/plagiarism metric validity, memorisation detection, diversity-metric validity
- [X] T009 [US1] Resolve identity of each included work in Crossref or DataCite (OpenAlex deferred to T016) and write per-reason negation and opposing_argument (passes why/because tests) in scratch `redteam-c18/case.json`
- [X] T010 [US1] Mark the CSV include rows for verified works and set base-rate counts per reason (screened, opposes, supports, mixed)

## Phase 4: User Story 2 - Audit of the paper's selection (P1, after T009)

**Goal**: per-reason audit of lit/C18.json against the red-team corpus.
**Independent test**: each reason has audit fields, verdict in {stands,narrow,concede,drop}, proposed_wording, must_answer.

- [X] T011 [US2] Unblind: read docs/lab/paper/evidence/literature/C18.json in full, docs/lab/paper/evidence/literature/review-round2-*.json (C18 parts), docs/lab/paper/evidence/literature/review-round3-C18.json if present, docs/lab/paper/argument-nodes/C18.md and the C18 section of docs/lab/paper/counterarguments.md
- [X] T012 [US2] Per reason: missed contrary works, cherry-picked/overstated links, directness disputes, base-rate comment, verdict, proposed wording, must_answer

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T013 [US3] Write claim_verdict, strongest_counterargument and proposed_claim_wording; assemble docs/lab/paper/evidence/literature/redteam-C18.json (indent=1, UTF-8, LF)

## Phase 6: Polish & validation

- [X] T014 Run quickstart.md checks 1-5 (JSON/JSONL/CSV parse, base rates match CSV, sha256 recomputed, quotes < 15 words, write-set via git status)
- [X] T015 Update the T00x ticks in specs/rp-155-c18-redteam/tasks.md and report to the lead

## Follow-up (open until OpenAlex budget resets)

- [X] T016 After the OpenAlex daily budget resets (midnight UTC), rerun the 36 preregistered queries on OpenAlex (bearer key header only, per-page 10, pages 1-2), append calls to docs/lab/paper/evidence/literature/search-log-redteam-C18.jsonl with source `openalex`, screen new hits into docs/lab/paper/evidence/literature/screening-redteam-C18.csv, resolve OpenAlex ids for included works in docs/lab/paper/evidence/literature/redteam-C18.json, and report any base-rate change (done 2026-12-03: 72 calls, no 429; 606 new rows; base_rate replaced, old kept as base_rate_crossref_datacite; 4 new included works; node C18 updated); redone 2026-12-04 via the shared OpenAlex client: 72 calls HTTP 200, log specs/rp-155-c18-redteam/openalex-rerun-2026-12-04.jsonl; 8 new records screened (7 irrelevant, 1 mixed), none included; base_rate screened +3/+1/+1/+3, R4 mixed 24->25, opposes/supports unchanged, no verdict change; identities 13 verified, 6 DOI mismatches recorded

## Dependencies

- T001-T002 → T003 → T004 → T005-T008 (parallel by reason) → T009 → T010 → T011 (unblind) → T012 → T013 → T014 → T015.
- T016 depends on the OpenAlex reset only; it does not block T015.

## Parallel example

T005, T006, T007 and T008 touch only per-reason scratch data and shared docs/pdf (distinct filenames) and can run
together.

## Implementation strategy

MVP = US1 (blind opposing case). US2 must not start before T009 is complete (blindness). US3 completes the output.
