# Tasks: Evidence C03-R3 (RP-048)

**Input**: Design documents from `specs/rp-048-c03-r3-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested; validation by quickstart.md.
**Order**: runs after RP-047; Phase B only after "proceed".

## Phase 1: Setup

- [X] T001 Snapshot `docs/lab/paper/lit/C03.json` to scratchpad `sk-c03/C03.before-rp048.json`
- [X] T002 [P] Recompute sha256 of `docs/pdf/brown2004-rule-vs-ga.pdf`, `docs/pdf/collins2016-aiedam-style.pdf`, `docs/pdf/arxiv-2309.08027.pdf`; compare with the `cache_sha256` values in `docs/lab/paper/lit/candidates/scout-music/C03-R3.json`

## Phase 2: Foundational

- [X] T003 [P] Resolve identities: Crossref DOI 10.1017/S1355771804000275 and 10.1017/S0890060414000687, OpenAlex W1573864769, W1968754505, W4386840110 (arXiv 2309.08027); compare title, authors, year, venue; log each lookup in `docs/lab/paper/lit/search-log-C03.jsonl`

## Phase 3: User Story 1 - Primary comparisons merged (P1)

**Goal**: >= 1 direct primary comparison counted under C03-R3. **Independent test**: quickstart steps 1-3.

- [X] T004 [US1] Read Brown 2004 locator (Sec 4, PDF p.3; Sec 6.1-6.8 and results table, PDF p.4-5) in `docs/pdf/brown2004-rule-vs-ga.pdf`; confirm rule-based melodies coherent but conservative, GA mutation alone poor, combination complementary
- [X] T005 [US1] Read Collins et al. locator (Sec 3 intro, PDF p.7; Sec 4.3.2 and Table 3, PDF p.21) in `docs/pdf/collins2016-aiedam-style.pdf`; confirm EMI rated more stylistically successful than constrained Markov excerpts and the selection-bias caveat
- [X] T006 [US1] Read Hsu and Greer locator (Results, PDF p.3-6) in `docs/pdf/arxiv-2309.08027.pdf`; confirm RNN lower pitch-class entropy than Markov and the rhythmic counterpart
- [X] T007 [US1] Merge each candidate that passed T002-T006 into C03-R3 `links` in `docs/lab/paper/lit/C03.json`: all scout fields kept, `"revision": 3` (integer), `"merged_from": "scout-music"`, Collins year as resolved by Crossref; Brown direct, Collins and Hsu-Greer indirect; skip work_keys already present
- [X] T008 [US1] Set `directness` "indirect" for doi:10.1613/jair.3908 and doi:10.3389/frai.2020.00014 in C03-R3; append the reason to C03-R3 `note`
- [X] T009 [US1] Write one row per candidate to `docs/lab/paper/lit/screening-C03.csv` (stage full_text, decision, reason, claim_reason C03-R3)

## Phase 4: User Story 2 - Argument note (P1)

- [X] T010 [US2] Rewrite C03-R3 `argument_note` in `docs/lab/paper/lit/C03.json` (<= 4 sentences): Brown shows distinct rule vs GA tendencies on one task and gains from combining them; Collins and Hsu-Greer show family-dependent outcomes; the reviews generalise; concede small, qualitative or single-style studies and no measured complementarity with general LLMs

## Phase 5: Polish

- [X] T011 Run quickstart.md steps 1-4 and contract checks; confirm other reasons unchanged against T001; JSON parses
- [X] T012 Record outcome for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001 → T002, T003 [P] → T004-T006 → T007-T009 → T010 → T011-T012. RP-049 starts after T011.

## Implementation strategy

MVP = Brown 2004 merged as the direct anchor; then the other two and the note.

## Phase 6: Convergence

- [ ] T013 Lead: independent re-review of the three revision-3 links in C03-R3 (Brown 2004 proposed direct; Collins et al. 2015 and Hsu and Greer 2023 indirect) and the two review-directness changes in `docs/lab/paper/lit/C03.json`, then rerun `docs/lab/paper/tools/integrate.py`; until then: implemented, awaiting re-review per FR-009 (missing; owned by the lead)

## Phase 7: Convergence

- [X] T014 Rewrite the C03-R3 argument_note so that only Brown 2004 plus the three reviews entail the reason; cite Collins et al. 2015 and Hsu and Greer 2023 as context only (both partial) per review-round3-C03.json argument_notes (contradicts)
