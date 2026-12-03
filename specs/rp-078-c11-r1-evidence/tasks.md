# Tasks: Evidence C11-R1 (RP-078)

**Input**: specs/rp-078-c11-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C11.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c11/
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [ ] T001 Ensure the scratch dir sk-c11/ exists for extracted text and registry responses (never inside the repo)

## Phase 2: Foundational
- [ ] T002 Re-read lit/C11.json after "proceed" and save C11-R1's current links (HELM, Biderman, Kapoor uncounted, OLMES), contrary keys and argument_note as a pre-merge snapshot sk-c11/rp-078-before.json (guards against concurrent edits)

## Phase 3: User Story 1 - Candidates verified and merged or dropped (P1)
Goal: HAL and Zhu et al. merged into C11-R1.links, Cai et al. into C11-R1.contrary, or each dropped with a logged reason.
Independent test: quickstart.md steps 1-2.
- [ ] T003 [P] [US1] Resolve identity of HAL (arxiv:2510.11977, OpenAlex W4415257516): title, authors, year, venue; check the "ICLR 2026" venue claim against OpenAlex locations or the PDF header, else set `version: "preprint"` and correct `venue`; log each call to lit/search-log-C11.jsonl with `"rp":"RP-078"`
- [ ] T004 [P] [US1] Resolve identity of Zhu et al. via Crossref works/10.52202/085713-5547 (User-Agent `MidiGenesis-research/0.1`); if unresolved, via OpenAlex W7197047848 and arXiv 2507.02825; log calls with RP-078
- [ ] T005 [P] [US1] Resolve identity of Cai et al. (arXiv 2504.04715) via OpenAlex (bearer header from openalex_key, never printed); fill `openalex`; log calls with RP-078
- [ ] T006 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2510.11977.pdf, docs/pdf/arxiv-2507.02825.pdf, docs/pdf/arxiv-2504.04715.pdf and compare with the recorded `cache_sha256` (f224b5ef..., 6bee0717..., 0397bc30...)
- [ ] T007 [US1] Extract the three PDFs' text to sk-c11/ and read the locators: HAL Sec 1 and Sec 4 findings 5-6, Fig. 2-3; Zhu Abstract, Sec 1, Sec 5.1-5.3; Cai Sec 4.1, Table 2, Fig. 3; correct any finding that does not match (paraphrase; quotes < 15 words)
- [ ] T008 [US1] Duplicate check: work_key, DOI and arXiv ID of each candidate against all C11 reasons' links and contrary lists in lit/C11.json
- [ ] T009 [US1] Assess directness of HAL and Zhu under the C10-C12 definition (mechanism tested in LLM agents or applications); where it differs from the scout's "indirect", write the new value to `directness` and the scout's to `directness_scout`
- [ ] T010 [US1] Re-read lit/C11.json, then append passing HAL and Zhu to C11-R1.links keeping every candidate field, with "revision": 3, "merged_from": "scout-llm", "music_domain": false, "verified": {identity, hash_match, locator_read, date, by: "RP-078"}; put HAL's own caveat (exposes, does not remove, scaffold effects) in `limitations`
- [ ] T011 [US1] Append passing Cai et al. to C11-R1.contrary keeping every candidate field, with "revision": 3, "merged_from": "scout-contra", "music_domain": false, "verified"
- [ ] T012 [US1] For any candidate failing T003-T008: do not merge; record the failing check for T015

## Phase 4: User Story 2 - Argument note follows from counted or merged evidence (P1)
Goal: C11-R1.argument_note, at most 4 sentences, names only counted links or merged items. Independent test: quickstart.md step 3.
- [ ] T013 [US2] Rewrite C11-R1.argument_note in lit/C11.json per research.md D5: HELM, Biderman, OLMES (counted) plus merged HAL and Zhu entail that implementation choices outside the model change scores and relative standing, so a common contract removes this confound; concede that a fixed format is itself a treatment (Sclar, Mizrahi, Tam, OLMES) and that the contract controls only the client side (Cai, if merged); set "argument_note_revision": 4
- [ ] T014 [US2] Count the note's sentences (<= 4) and check every named work against C11-R1.links and C11-R1.contrary

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [ ] T015 [US3] Append one row per candidate to lit/screening-C11.csv (stage=full_text, decision include|exclude, reason starting "RP-078:", claim_reason=C11-R1); Cai's row notes that it also bears on C11-R2
- [ ] T016 [US3] Confirm every T003-T005 registry call has a line in lit/search-log-C11.jsonl tagged RP-078

## Phase 6: Polish
- [ ] T017 Run quickstart.md steps 1-5 and fix any failure in the three lit files only
- [ ] T018 Validate lit/C11.json parses and C11-R1 still has 3 counted links and 3 direct; status for the lead: "implemented, awaiting re-review" (merged links uncounted until re-review)

## Dependencies
T001 → T002 → T003..T006 [P] → T007 → T008 → T009 → T010/T011/T012 → T013 → T014 → T015 → T016 → T017 → T018.
US2 depends on US1's merge decisions; US3 records US1's calls. Across features, RP-078 runs before RP-079, RP-080 and
RP-081, which serialise their writes to lit/C11.json in that order.

## Parallel opportunities
- T003, T004, T005 (registry) and T006 (hashes) touch different resources.

## Implementation strategy
MVP = US1 (merge decisions). Then US2 note, US3 logs, polish. Writes limited to lit/C11.json,
lit/search-log-C11.jsonl, lit/screening-C11.csv; no git writes; `.specify/feature.json` untouched.
