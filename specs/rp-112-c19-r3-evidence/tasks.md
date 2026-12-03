# Tasks: Evidence C19-R3 (RP-112)

**Input**: specs/rp-112-c19-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c19-r3-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c19/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C19.json). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Write a pre-merge snapshot of all four reasons and claim-level fields (C19-R3 counted 3, direct 1 Agnew et al.; contrary Longpre et al., Agnew et al.) to sk-c19/before-rp112.json from lit/C19.json
- [X] T002 [P] List the 2 candidates from lit/candidates/scout-eval/C19-R3.json with work_key, cache_file, cache_sha256, locator, verdict_proposed and directness in sk-c19/r3-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Re-read lit/C19.json just before editing; confirm the lead has said "proceed" and that only C19-R3 will be touched, in lit/C19.json
- [X] T004 Check for duplicates: compare each candidate's DOI, arXiv ID and title with every C19-R3 link and contrary entry; log the result in sk-c19/r3-candidates.txt

## Phase 3: User Story 1 - C19-R3 gains a music-community analysis and a second documentation audit (P1)

Goal: verified links from Stober and Dornis (legal analysis, music venue) and Bandy and Vincent (text-corpus audit).

Independent test: quickstart.md steps 1, 2, 4 and 7.

- [X] T005 [P] [US1] Verify identity of Stober and Dornis (Crossref 10.5334/tismir.258; OpenAlex W4414836178; arXiv 2502.15858 recorded) and Bandy and Vincent (arXiv 2105.05241; OpenAlex W3191483612; NeurIPS Datasets and Benchmarks twin looked up and recorded); log each lookup with notes starting "RP-112" in lit/search-log-C19.jsonl
- [X] T006 [P] [US1] Recompute sha256 of docs/pdf/tismir258-copyright.pdf (031ce5af...) and docs/pdf/arxiv-2105.05241.pdf (7f8c4367...) and record the comparison in specs/rp-112-c19-r3-evidence/verification.md
- [X] T007 [US1] Read Stober and Dornis Sec. 3.3.3 and the opening of Sec. 4 (p. 617); decide eligibility (reasoned legal analysis with cited law versus opinion only), word the finding as the authors' argument, set directness "indirect" (argued, not measured; relabelled from the scout's "direct") and music_domain true; record in specs/rp-112-c19-r3-evidence/verification.md
- [X] T008 [US1] Read Bandy and Vincent Abstract, Sec. 4.2 (pp. 6-7) and Sec. 4.3 (p. 10); confirm 7,185 unique books among 11,038 files and the copyright-notice finding; record in specs/rp-112-c19-r3-evidence/verification.md
- [X] T009 [US1] Merge each passing candidate into reasons[C19-R3].links keeping all scout fields and adding "revision": 3, "merged_from": "scout-eval", "music_domain" (Stober and Dornis true; Bandy and Vincent false) and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}; record the directness relabel in verification.notes, in lit/C19.json
- [X] T010 [US1] Add one screening row per candidate (7 columns; stage full_text; reason starting "RP-112:"; claim_reason C19-R3), including any drop, to lit/screening-C19.csv

## Phase 4: User Story 2 - The unreliability of licence metadata is conceded (P1)

Goal: the note states the joint entailment and concedes that metadata documents origins only when present and verified.

Independent test: quickstart.md step 3; contract item 4.

- [X] T011 [US2] Rewrite reasons[C19-R3].argument_note in 4 sentences or fewer (research R4): proposal (Gebru et al.) and argument (Stober and Dornis, if merged); audits (Longpre et al., Bandy and Vincent if merged, Agnew et al. with Lakh MIDI); concession (missing, wrong or inherited metadata; a third of music datasets likely infringing); transfer limit (datasets and training data, not per-reference records); create argument_note_revision = 4, in lit/C19.json
- [X] T012 [US2] Count the note's sentences and check that every work it names is counted (claim-evidence-matrix.csv) or merged by this feature; fix if not, in lit/C19.json

## Phase 5: Polish

- [X] T013 Check that every lookup from T005-T010 appears in lit/search-log-C19.jsonl and every candidate in lit/screening-C19.csv
- [X] T014 Validate the JSON (parse), the CSV (7 columns on every row) and the unchanged other reasons and claim-level fields (diff against sk-c19/before-rp112.json) for lit/C19.json and lit/screening-C19.csv
- [X] T015 Run quickstart.md steps 1-7 and append the counts ("counted 3 + merged pending M", dropped) and the ledger baseline mismatch (2/0 versus 3/1) for the lead under a "Results" heading in specs/rp-112-c19-r3-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (needs "proceed") → US1 → US2 (the note depends on the merges) → Polish.
- Within US1: T005 and T006 in parallel; T007-T008 need T006; T009 needs T005-T008.

## Parallel example

- T005 and T006 touch different sources and files and can run together.

## Implementation strategy

MVP: US1 (verified merges). Then US2 (note). Stop at "implemented, awaiting re-review"; the lead re-reviews, counts and
runs tools/integrate.py.

## Phase 6: Convergence

- [X] T016 Verify identity (Crossref; OpenAlex HTTP 429 on 2026-12-03), sha256 of the docs/pdf copy and the locator of Stalnaker et al. 2026 (doi:10.1145/3776739, RQ2 37.8%/27.6%, Sec. 6 15.4%/9.9%), Lee et al. 2026 (doi:10.1609/aaai.v40i45.41225, Abstract 122M, 60%) and Liang et al. 2024 (doi:10.1038/s42256-024-00857-z, Results 44.2%, 32.7%), and merge each into reasons[C19-R3].contrary with a bearing, merged_from "redteam-RP-156", revision 3, review_status "awaiting re-review", directness and music_domain per FR-008, in lit/C19.json per red team RP-156 C19-R3 missed_contrary and FR-001..FR-004 (missing)
- [X] T017 Update the existing Longpre et al. contrary entry with the measured 69-72% unspecified and 16-29% too-permissive figures (Sec. 3.1, Table 2 of the preprint, sha256 6766e913...), in lit/C19.json per red team RP-156 C19-R3 cherry_picking (partial)
- [X] T018 Concede R3: reword reasons[C19-R3].revised_text so licence records document a reference's declared origin and terms only when recorded at the point of use and checked; published metadata is mostly missing or wrong; in MidiGenesis the reference licence is an unverified user assertion with no verification step; add a wording_log entry citing RP-156, in lit/C19.json per red team RP-156 C19-R3 verdict concede and must_answer (contradicts)
- [X] T019 Rewrite reasons[C19-R3].argument_note (4 sentences or fewer): Gebru et al. and Stober and Dornis as a proposal and a legal argument that measure nothing; Longpre et al., Bandy and Vincent and Agnew et al. as audits whose main finding is metadata failure, recovered only by expert tracing; the Stalnaker, Lee and Liang audits; the MidiGenesis user-assertion limit, in lit/C19.json per FR-009 and red team RP-156 C19-R3 overstated_links and cherry_picking (partial)
- [X] T020 Record in the Agnew et al. link verification notes that it stays direct under the C19 rule (measured on music datasets; FR-008 keeps round-2 labels) but its main finding is contrary and is carried in reasons[C19-R3].contrary, so it supports only the narrowed wording (expert tracing recovers inherited licences), in lit/C19.json per red team RP-156 C19-R3 directness_disputes (partial)
- [X] T021 Add reasons[C19-R3].redteam_response answering every RP-156 C19-R3 audit item (3 missed_contrary, 2 cherry_picking, 2 overstated_links, 1 directness_dispute, base_rate_comment), the verdict and must_answer with answer_type codes, in lit/C19.json per red team RP-156 (missing)
- [X] T022 Log every T016 lookup in lit/search-log-C19.jsonl (notes "RP-112 redteam-RP-156") and add a screening row per T016 work (reason "RP-112: ...") to lit/screening-C19.csv, then validate JSON parse and 7-column CSV per FR-011 and FR-013 (missing)

## Phase 7: Convergence

- [X] T023 Restate reasons[C19-R3].revised_text to match the code: licence documentation records declared origin and terms only when an audit checks it; in MidiGenesis reference and licence labels are user declarations checked only for form (ReferenceCorpus::add accepts "original" or "approved:*" then discards the label, analysis.cpp:615-619, analysis.h:78-84; analyzeBatchDiversity accepts "original", "project:fixture:*" or "project:output:*" and does not store it, diversity.cpp:40-42, 101-103; licence text is stored only for archive assets, free text 1-300 chars, archive.cpp:50-53, and SoundFonts, non-empty and not "unknown", package.cpp:47-50); nothing is recorded for references, with a wording_log entry citing review-round3-C19, in lit/C19.json per review-round3-C19 argument_notes[C19-R3] and claim_wording (contradicts)
- [X] T024 Rewrite reasons[C19-R3].argument_note: Stober and Dornis partial (necessity, nothing measured); Bandy and Vincent supports only retrospective checked documentation; "at the point of use" dropped; the MidiGenesis sentence per T023; remove stale markers; correct the must_answer redteam_response item (no reference licence field; label not persisted), in lit/C19.json per review-round3-C19 links and redteam_answer_review (partial)
- [X] T025 Add verified source_url (download sha256 equal to cache_sha256) to the Stalnaker, Lee and Liang contrary entries, copy cache_source_url and cache_sha256 onto the Agnew contrary duplicate, set review_status "reviewed (review-round3-C19)" on reviewed merges, record Stober and Dornis verdict_proposed "partial", and add reasons[C19-R3].review_response, in lit/C19.json per review-round3-C19 provenance_check and contrary_reviews (partial)

## Phase 8: Convergence

- [X] T026 Restate reasons[C19-R3].revised_text with the review wording ("reliably only when an audit checks it"; "licence texts attached to material (archive assets, approved SoundFonts)") and fix argument_note and the must_answer response: the SoundFont rule (package.cpp:49) applies only to approved entries; "the only stored licence texts" becomes "the only licence texts attached to material", noting extension and worker manifests (src/qt/extensions.cpp:30-39, src/qt/worker.cpp:92) carry code and model licences, also unverified, per review-round4-C19 argument_notes[C19-R3] and claim_wording (contradicts)
- [X] T027 Version the Bandy and Vincent source_url to https://arxiv.org/pdf/2105.05241v1 (sha256 verified), add cache_file ax-2310.16787.pdf to the Longpre contrary duplicate, note the Agnew OJS PDF was fetched by browser, and add R3 review_response items, in lit/C19.json per review-round4-C19 provenance_review and contrary_reviews (partial)

## Phase 9: Convergence (review-round5-C19)

- [X] T028 Reword cache_source_note on the Agnew et al. link and contrary duplicate (scripted download succeeded with equal sha256 in review-round5-C19), with wording_log entries, per review-round5-C19 issue 2 (contradicts)
- [X] T029 Correct src/qt/worker.cpp:92 to :90 in reasons[C19-R3].argument_note and the round-4 review_response item (verified on origin/main a3408665), and add review-round5 items with answer_type to reasons[C19-R3].review_response, per review-round5-C19 issue 4 (contradicts)
