# Tasks: Evidence C08-R1 (RP-066)

**Input**: Design documents from `specs/rp-066-c08-r1-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: RP-066 runs first of the four C08 evidence features; all edit `docs/lab/paper/lit/C08.json` sequentially.
Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Snapshot the current `docs/lab/paper/lit/C08.json` to the scratchpad `sk-c08/C08.before-rp066.json` (read-only reference; not in the repository) and confirm the JSON parses
- [X] T002 Confirm `docs/pdf/repro-timetorewire-os2006.pdf` exists and recompute its sha256; compare with `cache_sha256` in `docs/lab/paper/lit/candidates/scout-repro/C08-R1.json`

## Phase 2: Foundational

- [X] T003 Resolve Polfreman, Sheppard and Dearden 2006 identity via Crossref (DOI 10.1017/S1355771806001543: title, authors, Organised Sound 11(3), pp. 229-242) and OpenAlex (bearer header, `select=` fields); append both queries to `docs/lab/paper/lit/search-log-C08.jsonl` as {date, source, query, filters, returned, examined, notes}

## Phase 3: User Story 1 - Counted support kept (P1)

**Goal**: three counted direct links unchanged. **Independent test**: quickstart step 1 shows at least `C08-R1 3 3`.

- [X] T004 [US1] In `docs/lab/paper/lit/C08.json` reason C08-R1, confirm the three existing links (Raffel and Ellis 2016, MusPy arXiv 2008.01951, Partitura arXiv 2206.01071) are unchanged and still `direct` as in `docs/lab/paper/claim-evidence-matrix.csv`; change nothing

## Phase 4: User Story 2 - Candidate verified and merged (P1)

**Goal**: Polfreman et al. verified and merged or dropped. **Independent test**: quickstart step 2.

- [X] T005 [US2] Extract text of `docs/pdf/repro-timetorewire-os2006.pdf` to the scratchpad and read the locator (Sec. 2, p. 231); confirm the finding (generic MIDI files stay loadable when proprietary sequencer data does not); note any discrepancy
- [X] T006 [US2] If T002, T003 and T005 pass: append the candidate to C08-R1 `links` in `docs/lab/paper/lit/C08.json` with all fields kept, `"revision": 3` (integer), `"merged_from": "scout-repro"`, `directness` "indirect", empty `openalex` filled only with the resolved ID; skip if the work_key or DOI is already present under C08-R1
- [X] T007 [US2] Write one row to `docs/lab/paper/lit/screening-C08.csv` (work_key, title, year, stage full_text, decision include|exclude, reason, claim_reason C08-R1)

## Phase 5: User Story 3 - Argument note (P2)

**Goal**: note follows only from counted or merged links. **Independent test**: quickstart step 3.

- [X] T008 [US3] Rewrite C08-R1 `argument_note` in `docs/lab/paper/lit/C08.json`: at most 4 sentences; MIDIfesto shows pervasiveness, MusPy and Partitura show toolkits read it and MusPy writes it, Polfreman et al. (unreviewed) add that generic MIDI outlives proprietary formats; keep the metadata concession unanswered; do not use Polfreman et al. for "toolkits write MIDI"

## Phase 6: Polish

- [X] T009 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-066-c08-r1-evidence/contracts/reason-evidence.md`; confirm reasons C08-R2..R4 are byte-identical to the T001 snapshot
- [X] T010 Record the outcome (links merged or dropped, counts as "counted + merged (unreviewed)") for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001-T003 → US1 (T004) → US2 (T005-T007) → US3 (T008) → T009-T010. RP-067 starts after T009.
Parallel: T002 and T003 [different resources], otherwise sequential (single shared file).

## Implementation strategy

MVP = US1 + US2 (verified merge). US3 follows in the same pass over C08-R1.

## Phase 7: Convergence

- [ ] T011 Lead: independently re-review the revision-3 Polfreman et al. link in C08-R1 (identity, locator Sec. 2 p. 231 and p. 241, directness indirect) and rerun `tools/integrate.py` so `docs/lab/paper/claim-evidence-matrix.csv` reflects the verdict per FR-010 (partial)

## Phase 8: Convergence

- [X] T012 Apply review-round3-C08.json to C08-R1 in `docs/lab/paper/lit/C08.json`: reword the Polfreman et al. sentence of the argument_note as context (authors recommend generic MIDI files and expect them to stay usable; an expectation, not a test) and correct the link's entailment so it no longer states an observation; record reviewer verdict partial (not countable) per FR-007, review R1 (contradicts)
