# Tasks: Evidence C14-R3 (RP-092)

**Input**: Design documents from `specs/rp-092-c14-r3-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: runs after RP-091 T011; all C14 evidence features edit `docs/lab/paper/evidence/literature/C14.json` sequentially.
Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Re-read `docs/lab/paper/evidence/literature/C14.json`, snapshot it to the scratchpad `sk-c14/C14.before-rp092.json`, confirm it parses, and re-derive the C14-R3 baseline (Mouret and Clune, Pugh et al., QDAIF counted, all indirect; Jonsson et al. partial)
- [X] T002 [P] Recompute sha256 of `docs/pdf/arxiv-1207.6083.pdf` and `docs/pdf/arxiv-1811.06804.pdf` and compare with `cache_sha256` in `docs/lab/paper/evidence/literature/candidates/scout-eval/C14-R3.json`

## Phase 2: Foundational

- [X] T003 [P] Resolve identities: Crossref 10.1561/2200000044 and OpenAlex W2138779671 (Kulesza and Taskar; cross-check the DOI against the arXiv 1207.6083 author version); Crossref 10.1145/3321707.3321796 and OpenAlex W2901187833 (Neumann et al.); compare author lists with Mouret, Clune, Pugh, Soros, Stanley; log each query in `docs/lab/paper/evidence/literature/search-log-C14.jsonl` with notes starting "RP-092 C14-R3"

## Phase 3: User Story 1 - Independent diversity support (P1)

**Goal**: two candidates verified and merged or dropped. **Independent test**: quickstart steps 1-2.

- [X] T004 [US1] Read the Kulesza and Taskar locator (Sec 1 and Fig. 2, PDF pp. 2-3; Sec 4 summarization, Table 4, PDF pp. 55-56) and the Neumann et al. locator (Abstract; Sec 2, pp. 3-7; Sec 3 Tables 2-3, pp. 9-12) with `pdftotext`; confirm the findings and the limits (small gains over MMR; no quality-only baseline; hand-chosen feature spaces)
- [X] T005 [US1] For each passing candidate: append to C14-R3 `links` in `docs/lab/paper/evidence/literature/C14.json` with all fields kept, `"revision": 3`, `"merged_from": "scout-eval"`, `"music_domain"` false unless the read text shows music; append to the end of Kulesza and Taskar's `entailment` that its support is limited to redundancy suppression (keep the scout text; analyze M1); skip duplicates
- [X] T006 [US1] Write one row per candidate to `docs/lab/paper/evidence/literature/screening-C14.csv` (stage full_text, decision include|exclude, reason, claim_reason C14-R3)

## Phase 4: User Story 2 - Missing direct evidence closed honestly (P1)

**Goal**: direct link or no-direct closure. **Independent test**: quickstart steps 1 and 3.

- [X] T007 [US2] Run >= 6 direct queries across >= 2 sources (OpenAlex with bearer header and `select=`, per-page <= 10; Crossref second): MAP-Elites music; quality diversity symbolic music generation; novelty search melody; diversity selection MIDI generation; determinantal point process music generation; illumination algorithm composition; log each with returned/examined counts tagged RP-092 in `docs/lab/paper/evidence/literature/search-log-C14.jsonl`
- [X] T008 [US2] Screen examined hits in `docs/lab/paper/evidence/literature/screening-C14.csv` (title or abstract stage; near-misses such as sound synthesis marked indirect); merge a hit only if it is open access, full text read and verified as in T002-T004; an abstract-only direct hit is recorded `access: "abstract_only"`, provisional and not counted
- [X] T009 [US2] If no direct link results, add a one-line `no_direct_search` to C14-R3 in `docs/lab/paper/evidence/literature/C14.json` naming the query families, sources and query count

## Phase 5: User Story 3 - Argument note concedes measure validity and X7's scope (P2)

**Goal**: honest note. **Independent test**: quickstart step 4.

- [X] T010 [US3] Rewrite C14-R3 `argument_note` in `docs/lab/paper/evidence/literature/C14.json`: at most 4 sentences; Mouret and Clune, Pugh et al. and QDAIF (overlapping authors, at most two independent sources) plus Kulesza and Taskar and Neumann et al. (unreviewed, independent groups) support per-region or redundancy-aware selection outside music; concede that diversity depends on a valid behaviour or similarity measure (Pugh et al.), that QDAIF's human QD score only tied a baseline, that no music study exists, and that X7 did not test this filter; Jonsson et al. not used as support; quotes under 15 words

## Phase 6: Polish

- [X] T011 Run quickstart.md steps 1-4 and the checks in `specs/rp-092-c14-r3-evidence/contracts/reason-evidence.md`; confirm C14-R1, R2, R4 and claim-level fields are byte-identical to the T001 snapshot
- [X] T012 Record the outcome (merged or dropped; counted 3; direct 0 or found; query count) for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

RP-091 T011 → T001 → T002, T003 (parallel) → US1 (T004-T006) → US2 (T007-T009) → US3 (T010) → T011-T012. RP-093
starts after T011.

## Parallel example

T002 and T003 are independent; T004 (reading PDFs) and T007 (registry queries) may overlap; writes to `lit/C14.json`
are sequential.

## Implementation strategy

MVP = US1 (independent support). US2 closes the direct-evidence gap honestly; US3 writes the note.

## Phase 7: Convergence

- [X] T013 Set Kulesza and Taskar (doi:10.1561/2200000044) `status` partial (no quality-only top-k baseline; 'begin' is lead sentences; lr+dpp vs dpp-greedy isolates learning; formal repulsion concerns similarity to chosen items, not one elite per region) and correct its locator to Sec 4.2.1, Table 4 (PDF p. 56) per review-round3-C14.json (contradicts)
- [X] T014 Set Neumann et al. (doi:10.1145/3321707.3321796) `status` partial (diversity EAs compared with each other; no quality-only baseline; spread is the optimized quantity; same defect as Jonsson) per review-round3-C14.json (contradicts)
- [X] T015 Set QDAIF (arxiv:2310.13032) directness direct under the C14 rule with a `directness_note` (LLM creative text, not music) and Jonsson et al. (arxiv:2606.09780) directness direct -> indirect (evolved sound synthesis) per review-round3-C14.json worker_field_fixes (contradicts)
- [X] T016 Rewrite C14-R3 `argument_note` with the review's replacements: QDAIF "(LLM creative text; direct under the C14 rule, not music)", the Kulesza/Neumann partial sentence ("neither is counted"), entailment opening "Mouret and Clune, Pugh et al. and QDAIF jointly entail ..."; keep the two-independent-sources and measure-validity concessions; <= 4 sentences; bump revision per FR-007 (contradicts)
- [X] T017 Append to C14-R3 `no_direct_search` "; one LLM creative-text study (QDAIF) is direct under the C14 rule" per review-round3-C14.json no_direct_search_review (partial)
- [X] T018 Validate `docs/lab/paper/evidence/literature/C14.json` parses and only C14-R3 changed in this phase per FR-010 (partial)

## Phase 8: Convergence

- [X] T019 Verify Nordmoen et al. 2021 (doi:10.3389/frobt.2021.639173) yourself and add it as a C14-R3 link (independent group; supports; indirect under both rules; merged_from redteam-RP-151, revision 3, awaiting re-review) per redteam R3 missed_support (missing)
- [X] T020 Add Astolfi et al. 2024 as a C14-R3 `contrary` entry (diversity costs realism and consistency) per R3 missed_contrary (missing)
- [X] T021 Resolve the Jonsson et al. (arxiv:2606.09780) dual use: move the partial link to `removed_links` with the reason and keep only its contrary entry per R3 cherry_picking (contradicts)
- [X] T022 Update C14-R3 `revised_text` to the red team's wording (adds Nordmoen; condition that the region measure captures musical difference; diversity can cost peak quality; no music test), log it, keep status per verdict stands (partial)
- [X] T023 Add `directness_music_rule` to every C14-R3 link (QDAIF direct only under the C14 rule) per R3 directness_disputes (partial)
- [X] T024 Rewrite C14-R3 `argument_note`: three independent groups now (Mouret/Clune/Stanley family, QDAIF shares them, Nordmoen independent), QDAIF human QD tie caveat, Nordmoen null transfer, answer must_answer (no evidence that the MidiGenesis similarity measure separates musically distinct candidates; conceded), <= 4 sentences per FR-007 (missing)
- [X] T025 Add `redteam_response` to C14-R3 answering every audit item, verdict, must_answer, base_rate_comment and the sc003_statement (missing)
- [X] T026 Add a screening row for Nordmoen et al. 2021 to `docs/lab/paper/evidence/literature/screening-C14.csv` per FR-009 (missing)
- [X] T027 Validate C14.json parses and only C14-R3 changed per FR-010 (partial)

## Phase 9: Convergence

- [X] T028 Replace the Nordmoen et al. 2021 (doi:10.3389/frobt.2021.639173) `finding` with the review's text (MAP-Elites best single solution, higher coverage and QD-score, only it filled every niche; after transfer it regained the best fitness; equal results only when all were seeded with its population); locator -> "Abstract; Sec III-A, Figs 4-8 (p. 8); Sec III-B, Fig. 11 (p. 9); Sec IV (pp. 15-16) of arXiv 2012.04375 v1"; record in `version` that the cached copy is the arXiv v1 preprint, not the published version; drop the null-transfer clause from `entailment`; note QDSA includes a curiosity score; keep review_status awaiting re-review per FR-003 and review-round4-C14.json links[] (contradicts)
- [X] T029 Remove "Nordmoen et al.'s advantage did not survive transfer" from the C14-R3 `argument_note`, mark Nordmoen uncounted pending re-review with the corrected result, and replace the Astolfi concession with "settings that raise set diversity can lower quality (Astolfi et al., image generators; no selection test)"; <= 4 sentences; bump revision per FR-007 (contradicts)
- [X] T030 Correct RT3-04 in C14-R3 `redteam_response`: no null transfer result (MAP-Elites regained the best fitness), and two independent groups (Mouret/Clune/Stanley cluster with QDAIF; the Oslo group), not three, per review-round4-C14.json redteam_answers_review (contradicts)
- [X] T031 Astolfi et al. (arxiv:2406.10429) C14-R3 contrary: locator -> Sec 3.1 (p. 7); `directness` -> indirect for R3 (no selection rule tested); bearing -> "in conditional image generators, settings that raised set diversity lowered realism and consistency; whether diversity-aware selection costs peak quality depends on whether it removes the top candidate, which no merged work tests for music" (transfers poorly to pool selection) per review-round4-C14.json contrary_reviews (contradicts)
- [X] T032 Replace "diversity can cost peak quality (Astolfi et al. 2024)" in C14-R3 `revised_text` with the set-diversity wording and add to `note` "red-team RP-151 verdict stands; status narrowed since round 2" per review-round4-C14.json status_review (partial)
- [X] T033 Fill `music_domain` on every C14-R3 link and contrary entry where missing and recompute `directness_music_rule` (direct only if music_domain and directness == "direct") per FR-002 and review-round4-C14.json directness_rule_review (partial)

## Phase 10: Convergence

- [X] T034 Nordmoen et al. (doi:10.3389/frobt.2021.639173) link: locator -> "Abstract; Sec III-A (p. 7), Figs 4-8 (pp. 8-10); Sec III-B (pp. 8-9), Fig. 11 (p. 11); Sec IV (pp. 13-15) of arXiv 2012.04375 v1"; `review_status` and `status` -> reviewed round 5: supports, indirect, countable; fix the page numbers in `verification` per review-round5-C14.json links[] (partial)
- [X] T035 C14-R3 `argument_note`: drop "uncounted until its corrected finding is re-reviewed" and add Nordmoen et al. to "Mouret and Clune, Pugh et al. and QDAIF jointly entail" as independent comparative support; <= 4 sentences; bump revision per FR-007 (partial)
- [X] T036 RT3-04 page numbers (Sec III-A p. 7; Sec III-B pp. 8-9; Fig. 11 p. 11; Sec IV pp. 13-15) and drop "uncounted until re-reviewed" there and in RT3-09; RT3-03 "Sec 4 read" -> Sec 3.1 per review-round5-C14.json redteam_answers_review (partial)
- [X] T037 Astolfi et al. (arxiv:2406.10429) R3 contrary `limitations`: replace "authors evaluate partly their own lab's models" with the corrected R1 text per review-round5-C14.json contrary_reviews (partial)
- [X] T038 Update the Nordmoen screening row in `docs/lab/paper/evidence/literature/screening-C14.csv` to "reviewed round 5, countable" per FR-009 (partial)

## Phase 11: Convergence

- [X] T039 Astolfi et al. (arxiv:2406.10429) R3 contrary `method`: add "and PerCo, the authors' image-and-text-to-image compression model" as in the R1 copy per review-round6-C14.json contrary_reviews (partial)
- [X] T040 C14-R3 `argument_note`: name which MidiGenesis similarity filters are meant (RMS objective-space distance in the ranking archive, src/analysis/ranking.cpp:142-157; a semantic descriptor in the discovery lab shortlist, src/generators/discovery_lab.cpp:399-411), verified at origin/main; <= 4 sentences; bump revision; wording_log per FR-008 and review-round6-C14.json argument_notes (partial)
