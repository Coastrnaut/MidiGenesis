# Tasks: Evidence C03-R4 (RP-049)

**Input**: Design documents from `specs/rp-049-c03-r4-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested; validation by quickstart.md.
**Order**: runs after RP-048; Phase B only after "proceed".

## Phase 1: Setup

- [X] T001 Snapshot `docs/lab/paper/evidence/literature/C03.json` to scratchpad `sk-c03/C03.before-rp049.json`
- [X] T002 [P] Recompute sha256 of `docs/pdf/arxiv-2311.01616.pdf` and `docs/pdf/arxiv-2412.07948.pdf`; compare with `docs/lab/paper/evidence/literature/candidates/scout-music/C03-R4.json`

## Phase 2: Foundational

- [X] T003 [P] Resolve identities: Crossref DOI 10.1109/ICASSP48485.2024.10446663; OpenAlex W4392902957 and W4405300913; arXiv 2311.01616 and 2412.07948; log in `docs/lab/paper/evidence/literature/search-log-C03.jsonl`

## Phase 3: User Story 1 - Music-domain links merged (P1)

**Goal**: >= 1 music-domain link under C03-R4. **Independent test**: quickstart steps 1-2.

- [X] T004 [US1] Read Gui et al. locator (Sec 1 and Sec 3.3 with Fig. 1, PDF p.1-2) in `docs/pdf/arxiv-2311.01616.pdf`; confirm FAD falls with sample count at model-dependent rates
- [X] T005 [US1] Read Retkowski et al. locator (Figs. 2-3 p.3; feature distribution estimation and Figs. 5-6 p.5-6) in `docs/pdf/arxiv-2412.07948.pdf`; confirm FMD stabilises only above a sample count
- [X] T006 [US1] Merge each verified candidate into C03-R4 `links` in `docs/lab/paper/evidence/literature/C03.json`: all fields kept, `"revision": 3` (integer), `"merged_from": "scout-music"`, directness indirect, entailment limited to the "several sampled outputs" clause; Gui et al. venue ICASSP 2024 with both IDs
- [X] T007 [US1] Write one row per candidate to `docs/lab/paper/evidence/literature/screening-C03.csv` (claim_reason C03-R4)

## Phase 4: User Story 2 - No-direct trail (P1)

**Goal**: 0-direct status defended. **Independent test**: quickstart step 1 (>= 6 queries).

- [X] T008 [US2] Run OpenAlex queries 1-5 from `specs/rp-049-c03-r4-evidence/research.md` (query 3 with 2023-2026 filter, query 5 a `cites:` chaining step); log each in `docs/lab/paper/evidence/literature/search-log-C03.jsonl`
- [X] T009 [US2] Run Crossref queries 6-7; log them
- [X] T010 [US2] Screen hits against "tests seed variance or seed reproducibility on symbolic music or LLM music generation"; one screening row per examined hit in `docs/lab/paper/evidence/literature/screening-C03.csv`
- [X] T011 [US2] If a hit qualifies: verify (OA PDF to `docs/pdf/`, sha256, locator) and add as a direct link with `"revision": 3`; otherwise add `no_direct_search` {scope, queries >= 6, sources ["openalex","crossref"], conclusion "none found"} to C03-R4

## Phase 5: User Story 3 - Note and contrary nuances (P2)

- [X] T012 [US3] Extend the `bearing` of contrary doi:10.52202/085713-5653 (Yuan et al.) with the FID Lottery SAME-SEED task-dependence nuance; extend the arxiv:2103.03098 contrary entry to cover both reviewer notes (randomize seeds; one case irreproducible with all seeds fixed); no new duplicate entries
- [X] T013 [US3] Rewrite C03-R4 `argument_note` (<= 4 sentences): training-seed studies show seeds can reverse comparisons; FID Lottery and the music sample-count studies support several sampled outputs; concede small sampling-seed share for a fixed model, no direct music seed study, and the task-dependent hardware limit
- [X] T014 [US3] Keep the revised text unless the final links contradict it; if changed, keep the original in `text`

## Phase 6: Polish

- [X] T015 Run quickstart.md steps 1-4 and contract checks; confirm other reasons unchanged against T001; JSON parses
- [X] T016 Record outcome for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001 → T002, T003 [P] → US1 (T004-T007) → US2 (T008-T011) → US3 (T012-T014) → T015-T016. RP-120 starts after T015.

## Implementation strategy

MVP = US1 (first music evidence for R4); then the trail and the nuances.

## Phase 7: Convergence

- [X] T017 Lead: independent re-review of the two revision-3 links in C03-R4 (Gui et al. 2024, Retkowski et al. 2024), the extended Bouthillier contrary entry and the `no_direct_search` trail in `docs/lab/paper/evidence/literature/C03.json`, then rerun `docs/lab/paper/tools/integrate.py`; until then: implemented, awaiting re-review per FR-010 (missing; owned by the lead) — done: lit/review-round3-C03.json (Gui et al. 2024 and Retkowski et al. 2024 supports, Bouthillier contrary accurate, R4 no_direct_search adequate); matrix regenerated 58648e90; ledger RP-049 done 0ff62d2e

## Phase 8: Convergence

- [X] T018 Restrict "model-dependent" bias in the C03-R4 argument_note to Gui et al. 2024; describe Retkowski et al. 2024 as small-sample overestimation converging above a test-set size; state seeds as necessary, not sufficient; drop "unreviewed" per review-round3-C03.json argument_notes (contradicts)

## Phase 9: Convergence

- [X] T019 Answer the R4 verdict "narrow": adapt the red-team proposed_wording (engine reproducible by design from a recorded plan and seed; LLM stage not) as revised_text and record it in `redteam_response` per redteam-C03.json (RP-140) reasons[R4].verdict (missing)
- [X] T020 Verify and merge Atil et al. 2024 (arXiv 2408.04667) as a C03-R4 contrary entry supplying the link for "fixed seeds do not make hosted LLMs deterministic", revision 3, merged_from "redteam-RP-140" per redteam-C03.json (RP-140) R4 audit.missed_contrary (missing)
- [X] T021 Limit the FID Lottery SAME-SEED tempering to aggregate metrics; Yuan and Atil are the closer analogue for long single LLM plans per redteam-C03.json (RP-140) R4 audit.cherry_picking (partial)
- [X] T022 State that the variance evidence rests on trained models and no link measures a procedural engine per redteam-C03.json (RP-140) R4 audit.overstated_links (partial)
- [X] T023 Answer R4 must_answer (how the LLM plan stage is reproduced or archived) in redteam_response per redteam-C03.json (RP-140) R4 must_answer (missing)

## Phase 10: Convergence

- [X] T024 Lead: independent re-review of the revision-3 C03-R4 contrary entry Atil et al. 2024 merged from redteam-RP-140, the narrowed revised_text and redteam_response, then rerun integrate.py per redteam-C03.json (RP-140) and the merge rule (revision 3 needs independent re-review) (missing; owned by the lead) — done: lit/review-round4-C03.json (Atil et al. 2024 'yes, but incomplete'), fix confirmed in review-round5-C03.json; matrix regenerated 58648e90

## Phase 11: Convergence

- [X] T025 Apply the reviewer's r4_revised_text_proposal (hosted LLMs only; local variation only across GPU type, count and batch size) per review-round4-C03.json claim_wording.r4_revised_text_proposal (contradicts)
- [X] T026 Extend Atil et al.: locator beyond the abstract (Fig. 1, Sec 5.1, Sec 8.1) and counterevidence (Sec 8.1: local unoptimised Llama3-8b deterministic); align its work_key with C01 (arxiv:2408.04667) per review-round4-C03.json contrary_reviews and consistency_notes (partial)
- [X] T027 Align the FID Lottery SAME-SEED contrary bearing with the argument_note (aggregate metrics only; does not temper the LLM-stage limit) per review-round4-C03.json argument_notes[R4] (contradicts)
- [X] T028 Add music_domain fields to every C03-R4 link and contrary entry (false for the ML seed studies) per review-round4-C03.json consistency_notes (missing)

## Phase 12: Convergence

- [X] T029 Add source_url and cache_sha256 (with cache_file) to the C03-R4 FID Lottery contrary entry (arxiv:2606.20536), copied from the same work's R4 link and re-hashed from docs/pdf per review-round5-C03.json contrary_reviews[R4 arxiv:2606.20536] (partial)
- [X] T030 Add source_url (arXiv 2506.09501 v2 PDF) and cache_sha256 to the Yuan et al. contrary entry (doi:10.52202/085713-5653) and trim its 'task-dependent' FID-Lottery nuance to match the argument_note per review-round5-C03.json contrary_reviews[R4 doi:10.52202/085713-5653] (partial)

## Phase 13: Convergence

- [X] T031 Add answer_type (equal to the recorded answer code) to the three C03-R4 redteam_response items that lack it per review-round6-C03.json structural_check (partial)
