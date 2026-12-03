# Tasks: Evidence C14-R1 (RP-090)

**Input**: Design documents from `specs/rp-090-c14-r1-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: RP-090 runs first of the four C14 evidence features; all edit `docs/lab/paper/lit/C14.json` sequentially.
Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Re-read `docs/lab/paper/lit/C14.json` (updated by f274dff4 and possibly by another agent), snapshot it to the scratchpad `sk-c14/C14.before-rp090.json` (not in the repository), confirm it parses, and re-derive the C14-R1 baseline (links; counted per `docs/lab/paper/claim-evidence-matrix.csv`: Freitas and Guimaraes, Jaques et al.; Cideron partial)
- [X] T002 [P] Recompute sha256 of `docs/pdf/scirea2017-metacompose-gpem.pdf`, `docs/pdf/arxiv-2511.17879.pdf`, `docs/pdf/arxiv-1811.02549.pdf` and compare with `cache_sha256` in `docs/lab/paper/lit/candidates/scout-eval/C14-R1.json`

## Phase 2: Foundational

- [X] T003 [P] Resolve identities: Crossref DOI 10.1007/s10710-017-9307-y and OpenAlex W2621854987 (MetaCompose); OpenAlex W4416815079 and arXiv 2511.17879 (Wu et al.); OpenAlex search for arXiv 1811.02549 (Caccia et al.); OpenAlex only with the bearer header and `select=`; append each query to `docs/lab/paper/lit/search-log-C14.jsonl` as {date, source, query, filters, returned, examined, notes} with notes starting "RP-090 C14-R1"

## Phase 3: User Story 1 - Conflict reason gains music-domain support (P1)

**Goal**: verified candidates merged with revision 3. **Independent test**: quickstart steps 1-2.

- [X] T004 [US1] Read the MetaCompose locator (Abstract; Sec 3.1, manuscript p. 7; Sec 5.2, pp. 13-14) with `pdftotext` and confirm the finding (three music-theory objectives, partially conflicting, Pareto front kept); note that conflict is asserted by design, not measured
- [X] T005 [US1] Read the Wu et al. locator (Sec 1 and Fig. 1, pp. 1-2; Tables 1-2, p. 15) and confirm that coherence-only optimization collapsed chord diversity and that adding a realism term improved both
- [X] T006 [US1] Read the Caccia et al. locator (Sec 1, p. 2; Sec 3 and Fig. 1, pp. 3-4) and confirm the temperature quality-diversity trade-off
- [X] T007 [US1] For each candidate passing T002-T006: append it to C14-R1 `links` in `docs/lab/paper/lit/C14.json` with all fields kept, `"revision": 3` (integer), `"merged_from": "scout-eval"`, `"music_domain"` (true for MetaCompose and Wu et al., false for Caccia et al.); skip a work_key already present; for a failing candidate do not merge
- [X] T008 [US1] Write one row per candidate to `docs/lab/paper/lit/screening-C14.csv` (work_key, title, year, stage full_text, decision include|exclude, reason, claim_reason C14-R1)
- [X] T009 [US1] (Not triggered: MetaCompose and Wu et al. verified as direct.) If no direct candidate (MetaCompose, Wu et al.) passed, run >= 6 direct queries across >= 2 sources, log them tagged RP-090, and add a one-line `no_direct_search` to C14-R1 in `docs/lab/paper/lit/C14.json`

## Phase 4: User Story 3 - Partial or method-dependent conflict at real strength (P2)

**Goal**: limits recorded in the merged entries. **Independent test**: fields of each merged entry.

- [X] T010 [US3] In the merged entries of `docs/lab/paper/lit/C14.json`, make sure `limitations` states "conflict asserted by design, not measured" (MetaCompose), `counterevidence` states the combined-reward result (Wu et al.) and Caccia et al. is marked as a set-level trade-off like Cideron; keep each scout's text and only append a narrowing sentence to the end of `entailment` or `limitations`, never replace it (analyze M1); change no other field

## Phase 5: User Story 2 - X7 stated honestly (P1)

**Goal**: note follows from counted or merged links and concedes X7. **Independent test**: quickstart step 3.

- [X] T011 [US2] Rewrite C14-R1 `argument_note` in `docs/lab/paper/lit/C14.json`: at most 4 sentences; Freitas and Guimaraes and Jaques et al. carry the reason, MetaCompose and Wu et al. (unreviewed) add symbolic-music cases; Caccia and Cideron are set-level only; concede joint optima (Akhter), method-dependent conflict (Wu's combined reward) and X7 as the paper's own counterevidence, reported as numbers only (near-zero correlations, median |rho| <= 0.22, read as neither conflict nor agreement; median 8 of 10 nondominated, expected with 5 objectives on a pool of 10) (analyze M2), not a link; quotes under 15 words

## Phase 6: Polish

- [X] T012 Run quickstart.md steps 1-5 and the checks in `specs/rp-090-c14-r1-evidence/contracts/reason-evidence.md`; confirm reasons C14-R2..R4 and claim-level fields are byte-identical to the T001 snapshot
- [X] T013 Record the outcome (merged or dropped per candidate; counted 2; awaiting re-review count; direct candidates) for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001 → T002, T003 (parallel) → US1 (T004-T009) → US3 (T010) → US2 (T011) → T012-T013. RP-091 starts after T012.
US3 runs before US2 because the note depends on the recorded limits.

## Parallel example

T002 (hashes) and T003 (registry lookups) touch different resources; T004-T006 read different PDFs and may run in
parallel; all writes to `lit/C14.json` are sequential.

## Implementation strategy

MVP = US1 (the new music-domain evidence). US3 records limits; US2 closes the reason with the honest note.
