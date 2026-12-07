# Tasks: Evidence C03-R2 (RP-047)

**Input**: Design documents from `specs/rp-047-c03-r2-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested; validation by quickstart.md.
**Order**: runs after RP-046 finishes its edits of `docs/lab/paper/evidence/literature/C03.json`; Phase B only after "proceed".

## Phase 1: Setup

- [X] T001 Snapshot `docs/lab/paper/evidence/literature/C03.json` to scratchpad `sk-c03/C03.before-rp047.json`; confirm C03-R2 has 4 links, 1 direct (MorpheuS)
- [X] T002 Confirm no scout candidate file exists for C03-R2 under `docs/lab/paper/evidence/literature/candidates/`

## Phase 2: Foundational

- [X] T003 Resolve the OpenAlex work IDs of MorpheuS (doi:10.1109/taffc.2017.2737984) and Wallis et al. 2011 (doi:10.5281/zenodo.849860) for the chaining step; log both lookups in `docs/lab/paper/evidence/literature/search-log-C03.jsonl`

## Phase 3: User Story 1 - Structural-parameter gap searched (P1)

**Goal**: gap closed by a verified link or documented. **Independent test**: quickstart steps 1-2.

- [X] T004 [US1] Run the planned OpenAlex queries 1-4 from `specs/rp-047-c03-r2-evidence/research.md` (`select=` fields, `per-page<=10`, query 4 with publication_year 2023-2026); log each in `docs/lab/paper/evidence/literature/search-log-C03.jsonl`
- [X] T005 [US1] Run the chaining query 5 (`cites:` MorpheuS or Wallis et al.) and log it in `docs/lab/paper/evidence/literature/search-log-C03.jsonl`
- [X] T006 [US1] Run Crossref queries 6-7 with `User-Agent: MidiGenesis-research/0.1` and log them in `docs/lab/paper/evidence/literature/search-log-C03.jsonl`
- [X] T007 [US1] Screen every examined hit by title/abstract against the inclusion rule "measured setting-versus-output correspondence for a structural parameter (form, length, repetition, phrase) of a training-free generator on symbolic music"; write one row per examined hit to `docs/lab/paper/evidence/literature/screening-C03.csv` (claim_reason C03-R2)
- [X] T008 [US1] For any included hit: fetch the lawful OA PDF to `docs/pdf/` (arXiv >= 3 s apart, 60 s on 429), record sha256 and source_url, read the locator, and add a link to C03-R2 in `docs/lab/paper/evidence/literature/C03.json` with the full umbrella schema and `"revision": 3`
- [X] T009 [US1] If no hit is included: add `no_direct_search` to C03-R2 in `docs/lab/paper/evidence/literature/C03.json` with {scope, queries (>= 6, each {date, source, query, returned, examined}), sources ["openalex","crossref"], conclusion "none found"}

## Phase 4: User Story 2 - Argument note (P2)

- [X] T010 [US2] Rewrite C03-R2 `argument_note` in `docs/lab/paper/evidence/literature/C03.json` (<= 4 sentences): MorpheuS tension and the two affect studies show measured correspondence; concede affect-only scope, MeloForm partial, and the structural-parameter search result

## Phase 5: Polish

- [X] T011 Run quickstart.md steps 1-3 and contract checks; confirm C03-R1, R3, R4 unchanged against the T001 snapshot; JSON parses
- [X] T012 Record the outcome for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001-T003 → T004-T006 (sequential, shared log) → T007 → T008 or T009 → T010 → T011-T012. RP-048 starts after T011.

## Implementation strategy

MVP = US1 (the gap is searched and documented); US2 refreshes the note.

## Phase 6: Convergence

- [X] T013 Lead: independent re-review of the two revision-3 links in C03-R2 (Aspromallis and Gold 2016, proposed direct; Braga et al. 2025, indirect) and of the extended revised_text in `docs/lab/paper/evidence/literature/C03.json`, then rerun `docs/lab/paper/tools/integrate.py`; until then: implemented, awaiting re-review per FR-008 (missing; owned by the lead) — done: lit/review-round3-C03.json (Aspromallis and Gold 2016 supports direct; Braga et al. 2025 partial), Aspromallis directness re-checked in review-round4-C03.json; matrix regenerated 58648e90; ledger RP-047 done 0ff62d2e
- [X] T014 Align the claim-level `revised_claim` sentence "no form or length parameter has an adherence study" in `docs/lab/paper/evidence/literature/C03.json` with C03-R2's new form-ending case study (narrow to "no graded form or length adherence study"), through RP-120 or the lead per FR-006 and spec §Context (partial)

## Phase 7: Convergence

- [X] T015 Add to the C03-R2 argument_note that Braga et al.'s rated pieces were author-chosen and that Aspromallis and Gold check their own outputs against their own rules; drop "unreviewed" markers per review-round3-C03.json argument_notes (partial)
- [X] T016 Replace the revised_claim last sentence verbatim with claim_wording.proposed_revised_claim_last_sentence and log it in wording_log per review-round3-C03.json claim_wording (partial)

## Phase 8: Convergence

- [X] T017 Answer the R2 verdict "concede": reword C03-R2 revised_text so it is true (directional shift under tested configurations, interactions, small base, learned control exists) and record it in `redteam_response` per redteam-C03.json (RP-140) reasons[R2].verdict (missing)
- [X] T018 Verify and merge Wiafe and Franti 2023 (doi:10.3934/aci.2023003) as a C03-R2 contrary entry, revision 3, merged_from "redteam-RP-140" per redteam-C03.json (RP-140) R2 audit.missed_contrary (missing)
- [X] T019 Verify and merge Dash and Agres 2024 (doi:10.1145/3672554) as a C03-R2 contrary entry per redteam-C03.json (RP-140) R2 audit.missed_contrary (missing)
- [X] T020 Verify and merge Guo et al. 2020 (arXiv 2010.06230) as a C03-R2 contrary entry per redteam-C03.json (RP-140) R2 audit.missed_contrary (missing)
- [X] T021 Add Wallis et al.'s Sec 4.1 caveat (parameter interactions make other configurations unpredictable) to its link and replace "followed" with "shifted in the intended direction" (r = 0.475, about 23% of variance) per redteam-C03.json (RP-140) R2 audit.cherry_picking and overstated_links (contradicts)
- [X] T022 Check AffectMachine-Classical's unit of analysis for R2 0.90/0.96 in the full text and state it on the link per redteam-C03.json (RP-140) R2 audit.overstated_links (partial)
- [X] T023 State Aspromallis and Gold (and MorpheuS) as single-case, design-property-like evidence and decide the directness label with a rationale per redteam-C03.json (RP-140) R2 audit.directness_disputes (partial)
- [X] T024 Answer R2 must_answer (parameter interaction, documentation gaps, procedural vs learned control) in redteam_response per redteam-C03.json (RP-140) R2 must_answer (missing)

## Phase 9: Convergence

- [X] T025 Lead: independent re-review of the three revision-3 C03-R2 contrary entries merged from redteam-RP-140 (Wiafe and Franti, Dash and Agres, Guo et al.), the conceded revised_text, the Wallis and AffectMachine limitations, the Aspromallis directness decision and redteam_response, then rerun integrate.py per redteam-C03.json (RP-140) and the merge rule (revision 3 needs independent re-review) (missing; owned by the lead) — done: lit/review-round4-C03.json (Wiafe and Franti, Dash and Agres, Guo et al., AffectMachine, redteam_response), fixes confirmed in review-round5-C03.json and review-round6-C03.json; matrix regenerated 58648e90

## Phase 10: Convergence

- [X] T026 Apply the reviewer's r2_revised_text_proposal (form endings honoured as the system's own rules prescribe, not a graded setting shift; Agres Sec 3.2.1 interaction; "the field's evaluations") per review-round4-C03.json claim_wording.r2_revised_text_proposal (contradicts)
- [X] T027 Rescope the Wiafe and Franti bearing to the field (neither Wallis nor AffectMachine is among its 18 studies) and add its Sec 5 (structure manipulated in none of 18) to the no-form-study gap per review-round4-C03.json contrary_reviews (contradicts)
- [X] T028 Fix Dash and Agres: locator (Sec 4.1 PDF pp.9-12, Table 1 p.15), reviewer re-count 8 of 18 confirmed, record the mixed bearing (most rule-based systems reliably generate affective music) per review-round4-C03.json contrary_reviews (partial)
- [X] T029 Add Fig. 3 (PDF pp.6-7) to the Guo et al. locator for the interaction clause per review-round4-C03.json contrary_reviews (partial)
- [X] T030 Add AffectMachine's own valence-on-arousal dependence (F = 11, p < 0.01, Sec 3.2.1) to its counterevidence per review-round4-C03.json links[R2 AffectMachine] (partial)
- [X] T031 Answer the remaining red-team R2 gaps in redteam_response: the reason FIGARO is not merged, and arXiv 2108.01450 (Is Disentanglement enough?) per review-round4-C03.json redteam_response_review[R2] (missing)
- [X] T032 Add music_domain fields to every C03-R2 link and contrary entry per review-round4-C03.json consistency_notes (missing)

## Phase 11: Convergence

- [X] T033 Replace "count by the red team from the extracted table" in the Dash and Agres (doi:10.1145/3672554) C03-R2 contrary finding with "reviewer re-count, round 4" and align its verification note per review-round5-C03.json contrary_reviews[R2 doi:10.1145/3672554] (partial)

## Phase 12: Convergence

- [X] T034 Add answer_type (equal to the recorded answer code) to the ten C03-R2 redteam_response items that lack it per review-round6-C03.json structural_check (partial)
- [X] T035 Replace "Unreviewed until the lead re-review" in the Dash and Agres contrary verification with the round-6 review outcome per review-round6-C03.json contrary_reviews[R2 doi:10.1145/3672554] (partial)
