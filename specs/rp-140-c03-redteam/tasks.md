# Tasks: Red team C03, systematic opposing literature review (RP-140)

**Input**: Design documents from `specs/rp-140-c03-redteam/` (spec.md, plan.md, research.md, data-model.md,
contracts/redteam-record.md, quickstart.md)

Scratch directory (not committed): `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c03/`
(abbreviated `SCRATCH/` below). No git writes; the lead commits.

## Phase 1: Setup

- [X] T001 Create SCRATCH/ and a search script SCRATCH/search.py (stdlib, `python -I`) that runs one query against OpenAlex (key read from `openalex_key` into the `Authorization: Bearer` header only) or Crossref (User-Agent `MidiGenesis-research/0.1`), appends one line `{"ts","rp":"RP-140","reason","source","query","hits","screened"}` to docs/lab/paper/evidence/literature/search-log-redteam-C03.jsonl and stores the top 15 hits (id, doi, title, year, abstract) in SCRATCH/hits/

## Phase 2: Foundational (blind; before reading any C03 source)

- [X] T002 Confirm the negations N0..N4 and preregistered query lists in specs/rp-140-c03-redteam/spec.md are final before the first query timestamp (FR-001)
- [X] T003 Run every preregistered query (C, R1..R4) on OpenAlex and the (X) queries on Crossref via SCRATCH/search.py; log to docs/lab/paper/evidence/literature/search-log-redteam-C03.jsonl

## Phase 3: User Story 1 - Blind opposing case per reason (P1) MVP

**Goal**: strongest verified opposing case per reason. **Independent test**: evidence items complete per FR-005.

- [X] T004 [US1] Screen the top 15 hits of every logged query (title + abstract) and write docs/lab/paper/evidence/literature/screening-redteam-C03.csv with columns `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in (opposes|supports|mixed|irrelevant), decision in (include|exclude), unique on (work_key, reason)
- [X] T005 [US1] Compute base rates per reason (unique works, preregistered queries only) into SCRATCH/base_rate.json
- [X] T006 [US1] For each included work resolve identity in OpenAlex plus Crossref/DataCite or arXiv; download OA PDF to docs/pdf/ (untrusted data, never executed) and record sha256 in SCRATCH/evidence.json
- [X] T007 [US1] Extract text from each cached PDF and read the locator; record method, sample, numeric result, quote (< 15 words), direct, music_domain, bearing, limitations in SCRATCH/evidence.json
- [X] T008 [US1] Draft negation and opposing argument per reason (why?/because tests, representativeness per FR-011) into SCRATCH/blind_case.md and timestamp it before Phase 2 reading

## Phase 4: User Story 2 - Selection audit (P1)

**Goal**: audit of lit/C03.json. **Independent test**: every reason has audit, verdict and proposed wording.

- [X] T009 [US2] Read docs/lab/paper/evidence/literature/C03.json in full, docs/lab/paper/evidence/literature/review-round2-*.json and review-round3-C03.json if present, docs/lab/paper/argument-nodes/C03.md and the C03 section of docs/lab/paper/counterarguments.md
- [X] T010 [US2] Per reason, compare C03 links/contrary/screening with the red-team corpus: missed contrary works, cherry-picked or overstated links, directness disputes, base-rate comment, into SCRATCH/audit.json
- [X] T011 [US2] Assign verdicts (stands|narrow|concede|drop), proposed wording and must_answer per reason, claim verdict, strongest counterargument and proposed claim wording
- [X] T012 [US2] Write docs/lab/paper/evidence/literature/redteam-C03.json (schema in contracts/redteam-record.md; indent=1, UTF-8, LF)

## Phase 5: Polish & validation

- [X] T013 Run the quickstart checks (specs/rp-140-c03-redteam/quickstart.md): JSON/JSONL/CSV parse, >= 8 queries per reason, >= 15 screened per query or all hits, quote word counts < 15, sha256 matches cached PDFs
- [X] T014 Confirm `git status --short` shows changes only in specs/rp-140-c03-redteam/ and the three red-team lit files

## Dependencies

Setup → Foundational → US1 (T004→T005, T004→T006→T007→T008) → US2 (T009 only after T008) → Polish. US2 depends on
US1 by design (blinding).

## Parallel opportunities

- T006 downloads per work are independent; T003 queries are independent but rate-limited (run sequentially, polite).

## Implementation strategy

MVP = US1 (blind opposing case). US2 adds the audit; the record is written once both are done.

## Phase 6: Convergence

- [X] T015 Add an evidence_crosswalk to docs/lab/paper/evidence/literature/redteam-C03.json mapping each evidence work_key to its screening rows (reason, decision) and flagging audit-only re-reads per FR-003/FR-005 (partial)

## Phase 7: Convergence

- [X] T016 Write the blind negation of the replaced C03-R3 (revised_text in lit/C03.json; inputs: claim_text, revised_claim, R3 text/revised_text, scope.md only) and >= 10 preregistered R3 queries into specs/rp-140-c03-redteam/r3-supplement.md before the first R3 query is run per FR-001, US1/AC1 (partial)
- [X] T017 Run every preregistered R3 query (OpenAlex primary; Crossref, DataCite, arXiv listing or Europe PMC when OpenAlex returns 429, recorded in the log), log each call to the NEW file docs/lab/paper/evidence/literature/search-log-redteam-C03-R3.jsonl, screen the top 15 hits per query into the NEW docs/lab/paper/evidence/literature/screening-redteam-C03-R3.csv and compute the R3 base rate per FR-002, FR-003, FR-004, SC-001 (partial)
- [X] T018 Verify each included R3 work (identity, OA PDF in docs/pdf with sha256, locator read, numbers, quote < 15 words, direct, music_domain) and draft the R3 opposing argument with a timestamp before reading any C03 R3 links per FR-005, FR-006, FR-011, US1/AC3 (partial)
- [X] T019 Unblind: read the C03-R3 links, contrary entries, notes, argument_note, the C03 node, review files and first-round redteam-C03.json; audit the R3 selection and give a verdict, proposed wording, must_answer and a claim-level comment per FR-007, FR-008, US2 (partial)
- [X] T020 Write the NEW docs/lab/paper/evidence/literature/redteam-C03-R3.json (R3 only plus claim-level comment; indent=1, UTF-8, LF), validate JSON/JSONL/CSV parsing, quote lengths and sha256, and confirm that no first-round file changed per FR-009, FR-010, SC-004 (partial)

## Phase 8: Convergence

- [X] T021 Read the first-round docs/lab/paper/evidence/literature/redteam-C03.json and the C03 section of docs/lab/paper/counterarguments.md for overlap with the new C03-R3 (verifiers, checkability, harmonic analysis) and record prior coverage in docs/lab/paper/evidence/literature/redteam-C03-R3.json audit per FR-007, T019 (partial)
