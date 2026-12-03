# Tasks: Evidence C08-R2 (RP-067)

**Input**: Design documents from `specs/rp-067-c08-r2-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: second of the four C08 evidence features (after RP-066 T009); all edit `docs/lab/paper/lit/C08.json`
sequentially. Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Snapshot the current `docs/lab/paper/lit/C08.json` to the scratchpad `sk-c08/C08.before-rp067.json` (read-only reference) and confirm the JSON parses
- [X] T002 Confirm `docs/pdf/repro-mirdata-ismir2019.pdf` exists and recompute its sha256; compare with `cache_sha256` in `docs/lab/paper/lit/candidates/scout-repro/C08-R2.json`

## Phase 2: Foundational

- [X] T003 Resolve Bittner et al. 2019 (mirdata) identity via DataCite/Zenodo (DOI 10.5281/zenodo.3527749; record 3527750; title, authors, ISMIR 2019 pp. 99-106) and OpenAlex (bearer header, `select=` fields); record a concept vs version DOI difference if found; append the queries to `docs/lab/paper/lit/search-log-C08.jsonl`

## Phase 3: User Story 1 - Counted support kept (P1)

**Goal**: three counted links unchanged. **Independent test**: quickstart step 1 shows at least `C08-R2 3 1`.

- [X] T004 [US1] In `docs/lab/paper/lit/C08.json` reason C08-R2, confirm the three existing links (Raffel and Ellis 2016 direct; Huang and Yang 2020 and Fradet et al. 2023 indirect) and two contrary entries are unchanged and match `docs/lab/paper/claim-evidence-matrix.csv`; change nothing

## Phase 4: User Story 2 - Candidate verified and merged (P1)

**Goal**: mirdata verified and merged or dropped. **Independent test**: quickstart step 2.

- [X] T005 [US2] Extract text of `docs/pdf/repro-mirdata-ismir2019.pdf` to the scratchpad and read the locator (Sec. 4.2, pp. 101-102, Figs. 3-5); confirm the finding (missing iKala time stamps inferred five ways; choice changes melody metrics); note any discrepancy
- [X] T006 [US2] If T002, T003 and T005 pass: append the candidate to C08-R2 `links` in `docs/lab/paper/lit/C08.json` with all fields kept, `"revision": 3` (integer), `"merged_from": "scout-repro"`, `directness` "indirect", `limitations` keeping "audio annotation files, not MIDI"; fill empty identity fields only with resolved values; skip if already present under C08-R2
- [X] T007 [US2] Write one row to `docs/lab/paper/lit/screening-C08.csv` (work_key, title, year, stage full_text, decision include|exclude, reason, claim_reason C08-R2)

## Phase 5: User Story 3 - Argument note (P2)

**Goal**: note follows only from counted or merged links. **Independent test**: quickstart step 3.

- [X] T008 [US3] Rewrite C08-R2 `argument_note` in `docs/lab/paper/lit/C08.json`: at most 4 sentences; Raffel and Ellis make onsets and beats computable from tick and tempo; Huang and Yang, and Fradet et al. show the timing encoding decides what metrical information is explicit; mirdata (unreviewed) as an audio-annotation analogy for why stored timing matters; keep the metrical-level concession

## Phase 6: Polish

- [X] T009 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-067-c08-r2-evidence/contracts/reason-evidence.md`; confirm reasons C08-R1, R3 and R4 are byte-identical to the T001 snapshot
- [X] T010 Record the outcome for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

RP-066 T009 → T001-T003 → US1 (T004) → US2 (T005-T007) → US3 (T008) → T009-T010. RP-068 starts after T009.
Parallel: T002 and T003 [different resources], otherwise sequential (single shared file).

## Implementation strategy

MVP = US1 + US2 (verified merge). US3 follows in the same pass over C08-R2.

## Phase 7: Convergence

- [ ] T011 Lead: independently re-review the revision-3 mirdata (Bittner et al. 2019) link in C08-R2 (identity incl. concept vs version DOI, locator Sec. 4.2 pp. 101-102, directness indirect as an audio-annotation analogy) and rerun `tools/integrate.py` so `docs/lab/paper/claim-evidence-matrix.csv` reflects the verdict per FR-010 (partial)

## Phase 8: Convergence

- [X] T012 Apply review-round3-C08.json to the mirdata link in C08-R2: keep the concept DOI as work_key, add `doi_version` 10.5281/zenodo.3527750, locator "Sec. 4.2 (pp. 101-102), Figs. 3-6" per FR-005, review R2 (partial)
- [X] T013 Rewrite the C08-R2 argument_note mirdata sentence: name the clause it supports (what timing is stored explicitly decides what tools agree on), keep "likely" hedged as the authors' inference, remove "unreviewed" per FR-007, review R2 (partial)
