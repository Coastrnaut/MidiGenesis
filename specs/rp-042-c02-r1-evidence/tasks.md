# Tasks: Evidence C02-R1 (RP-042)

**Input**: specs/rp-042-c02-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c02-r1-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c02/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C02.json). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Read the current C02-R1 entry (links, contrary, argument_note, wording_log) and record a pre-merge snapshot (counts: counted 2, direct 0, partial 1) in the scratch file sk-c02/r1-before.json from lit/C02.json
- [X] T002 [P] Read lit/candidates/scout-music/C02-R1.json and list both candidates with work_key, cache_file, cache_sha256, locator and verdict_proposed in sk-c02/r1-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Re-read lit/C02.json just before editing, and confirm the lead has said "proceed" and no other writer holds the file (spec: concurrent edit edge case) in lit/C02.json
- [X] T004 Check for duplicates: compare both candidates (DOIs, arXiv IDs, titles) with all C02-R1 links and contrary entries, and note the MusicFrameworks key rule ("one DataCite-resolving key shared with C01") in sk-c02/r1-candidates.txt

## Phase 3: User Story 1 - three verified links with a direct one (P1)

Goal: C02-R1 reaches at least 3 counted-or-merged verified links, with at least 1 direct, or it gets a
no_direct_search trail.

Independent test: quickstart.md steps 1, 2, 4 and 5.

- [X] T005 [P] [US1] Verify MusicFrameworks identity: DataCite for 10.5281/zenodo.5574609 and 10.5281/zenodo.5625667, plus OpenAlex W3196954682 (bearer header from the key file, never printed); choose the key and log both lookups in lit/search-log-C02.jsonl
- [X] T006 [P] [US1] Verify the IJCNN 2021 hierarchical-RNN identity: Crossref 10.1109/ijcnn52387.2021.9533493 plus OpenAlex/arXiv 2102.09794; log it in lit/search-log-C02.jsonl
- [X] T007 [P] [US1] Compute the sha256 of docs/pdf/arxiv-2109.00663.pdf and docs/pdf/arxiv-2102.09794.pdf, compare them with the scout values (22730e83..., 9f788712...) and record the result in sk-c02/r1-verify.json
- [X] T008 [US1] Read the MusicFrameworks locators (Sec 4.1 and Table 1, p.4; Sec 4.2, p.5; Sec 4.3, Figs 8-9, pp.5-6) in docs/pdf/arxiv-2109.00663.pdf; check the finding (rated above generation without frameworks; 92% basic-melody following) and the counterevidence (short phrases competitive); decide directness under FR-012 ("whole-song upper layer" plus a flat comparison) in sk-c02/r1-verify.json
- [X] T009 [US1] Read the IJCNN locators (Abstract, p.1; Sec VI-D and Table V) in docs/pdf/arxiv-2102.09794.pdf; check the compression ratio and the listener ratings (3.32 vs 2.85; 3.42 vs 2.80) and confirm "indirect" (no whole-song layer) in sk-c02/r1-verify.json
- [X] T010 [US1] Merge each passing candidate into reasons[C02-R1].links, keeping all scout fields and adding "revision": 3, "merged_from": "scout-music" and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}; record the alternative Zenodo DOI in notes, in lit/C02.json
- [X] T011 [US1] Add one screening row per candidate (stage full_text, decision include/exclude, reason including the verification result, claim_reason C02-R1) to lit/screening-C02.csv
- [X] T012 [US1] If no direct link survives, run at least 3 new targeted queries (OpenAlex plus Crossref), log them, and write reasons[C02-R1].no_direct_search with at least 6 queries over at least 2 sources in lit/C02.json and lit/search-log-C02.jsonl

## Phase 4: User Story 2 - argument note (P1)

Goal: The note follows only from counted and merged links and concedes the strongest counterevidence.

Independent test: quickstart.md step 3; contract item 4.

- [X] T013 [US2] Rewrite reasons[C02-R1].argument_note in 4 sentences or fewer:
  1. Joint entailment from Wang 2024, MELONS and the merged links (MusicFrameworks or Hierarchical RNN marked
     provisional). Compose & Embellish is not used as support while it is partial.
  2. Answer: labels or graphs given to flat generators did not help (Jazz Transformer SI15, PopMNet 2.31 vs 2.41,
     Museformer extensions).
  3. Concede that implicit priors (Museformer) also help, and that the evidence is association across trained models.

  Edit lit/C02.json.
- [X] T014 [US2] Count the sentences and check that every work named in the note is counted (claim-evidence-matrix.csv) or merged in this feature; fix the note if not, in lit/C02.json

## Phase 5: User Story 3 - search recorded (P2)

Independent test: quickstart.md step 5.

- [X] T015 [US3] Check that every lookup from T005-T012 appears in lit/search-log-C02.jsonl with date, source, query, returned, examined and notes "RP-042", and that both candidates appear in lit/screening-C02.csv

## Phase 6: Polish

- [X] T016 Validate the JSON (parse), the CSV (constant column count) and the unchanged other reasons (diff against the sk-c02/r1-before.json snapshot) for lit/C02.json and lit/screening-C02.csv
- [X] T017 Run quickstart.md steps 1-5 and record the counts (counted / merged / partial / dropped) for the lead's report in specs/rp-042-c02-r1-evidence/quickstart.md (results appended under a "Results" heading)

## Dependencies

- Phase 1 → Phase 2 (needs "proceed") → US1 → US2 (the note depends on the merged links) → US3 → Polish.
- Within US1: T005, T006 and T007 run in parallel; T008 and T009 need T007; T010 needs T005-T009; T012 runs only if
  no direct link survives.

## Parallel example

- T005, T006 and T007 (different registries and files) can run together; T002 runs alongside T001.

## Implementation strategy

MVP: US1 (verified merge). Then US2 (note), then US3 (log check). Stop at "implemented, awaiting re-review"; the lead
re-reviews, counts and runs tools/integrate.py.

## Implementation notes (2026-12-03, Phase B)

- T003: lead said "proceed"; C02.json re-read after the review-fix commit f274dff4. That pass reworded C02-R1 to "a whole-song upper layer (a form plan or a lead sheet)", so Compose & Embellish is labelled direct but stays partial (not counted) until re-review.
- T005-T009: both candidates verified (DataCite, Crossref, OpenAlex; sha256 match in docs/pdf; locators read). Both dropped (see the search log, RP-042): MusicFrameworks copies the section structure in every listening condition and rates melody liking on ~1 min excerpts (the revision-2 review drop stands); CM-HRNN is a bar-level hierarchy rated on 13-44 s fragments.
- T010: nothing merged. T011: 4 screening rows (2 excludes, 1 deferred lead, 1 audio exclude).
- T012: no_direct_search written (one line); trail of 6 new queries over OpenAlex and Crossref plus 4 earlier ones.
- T013 deviation: the note no longer uses Compose & Embellish as support; it is named as the partial direct contrast.
- Reviewer checklist checklists/evidence.md left open for the independent reviewer (lead decision).

## Phase 7: Convergence

- [X] T018 Read the full text of the deferred lead CAST (Sci Rep 2026, doi:10.1038/s41598-026-46750-0, gold OA): verify identity, cache the PDF in docs/pdf with its sha256, read the skeleton-vs-MuseFormer comparison, and merge it into C02-R1 (with "music_domain": true) only if it compares whole-piece structure with a flat baseline, in lit/C02.json per SC-001 (partial)
- [X] T019 Lead: independently re-review Compose & Embellish against the reworded C02-R1 (whole-song upper layer, form plan or lead sheet); if it counts, R1 reaches 3 links with 1 direct and the no_direct_search line can be retired, in lit/C02.json and claim-evidence-matrix.csv per SC-001 and SC-002 (partial)

Status: implemented, awaiting re-review.

## Phase 8: Convergence

- [X] T020 Relabel Wang 2024 and MELONS "directness": "direct" with "lead_fix": "directness per music-claim rule (lead, round 3)" in lit/C02.json per review-round3-C02 reasons[C02-R1] and the lead's music-claim rule (contradicts)
- [X] T021 Mark Compose & Embellish as counted direct support (review round 3: supports); keep its caveats in limitations: one flat baseline, shared 8-bar real prompt, naive repetition scores far higher on SI so the listener ratings (15 subjects, full songs, p<.01) carry the result, in lit/C02.json per review-round3-C02 links[C&E] (partial)
- [X] T022 Downgrade CAST: "directness": "direct" (domain) but not support; add the reviewer's protocol problems to limitations (reference-SSM metric, unspecified skeleton source, Table 7 near-identity to extracted skeleton, <=1000 tokens, no listening test, unmatched capacity, table inconsistencies) and a lead_fix, in lit/C02.json per review-round3-C02 links[CAST] (contradicts)
- [X] T023 Rewrite reasons[C02-R1].argument_note (CAST as concession only; C&E as the one direct whole-song comparison; SI rewards naive repetition) and replace the stale no_direct_search line with the reviewer's text, in lit/C02.json per review-round3-C02 argument_notes and no_direct_search_review (contradicts)
- [X] T024 Log the round-3 fixes (notes "RP-042 round-3 fix") in lit/search-log-C02.jsonl and update quickstart Results per FR-009 (missing)

## Phase 9: Convergence

- [X] T025 Answer the R1 verdict "narrow": adopt or adapt the red-team proposed_wording as reasons[C02-R1].revised_text (trained generators; lead sheet or copied structure; one 15-listener study; unvalidated indicators; Schön & Tompits; no LLM-written form plan) and log it in wording_log, per redteam-C02.json (RP-139) reasons[R1].verdict (contradicts)
- [X] T026 Verify (Crossref/DataCite/arXiv, cached PDF, sha256, locator) and merge Kader & Karmaker 2025 (arXiv 2509.00051) into C02-R1 contrary as revision 3 with merged_from "redteam-RP-139", per reasons[R1].audit.missed_contrary (missing)
- [X] T027 Verify and merge Bhandari & Colton 2024 (doi 10.1007/978-3-031-56992-0_3) into C02-R1 contrary as revision 3, merged_from "redteam-RP-139", per reasons[R1].audit.missed_contrary (missing)
- [X] T028 State in Wang et al. 2024's limitations that it shows fidelity to a form copied from real songs, not that planning a form improves structure, per reasons[R1].audit.cherry_picking (partial)
- [X] T029 Add to MELONS that the same paper's structure-conditioned PopMNet arm scored 2.31 vs 2.41 for the unconditioned baseline, per reasons[R1].audit.overstated_links (partial)
- [X] T030 Record reasons[C02-R1].redteam_response answering every R1 finding (C&E lead sheet, Wang, MELONS, Kader, Bhandari, Schön, Dai 2022, no LLM-written plan, base rate) with a/b/c/d and the must_answer, and update argument_note, per reasons[R1].must_answer (missing)
- [X] T031 Log the red-team reconciliation (notes "RP-042 red-team RP-139") in lit/search-log-C02.jsonl, recording the identity source used, and update quickstart Results (missing)

## Phase 10: Convergence

- [X] T032 Replace the false Wang 2024 limitation ("copied from real songs") with "Form is given (author-specified in the evaluations); both baselines also receive the phrase labels" and record its Sec 5.3 whole-song survey (57 participants, 32 measures, 3 selected samples per model, significantly better structure ratings), with directness direct, per review-round4-C02 links[Wang] (contradicts)
- [X] T033 Add to MELONS counterevidence PopMNet-R 2.54 (real-song graph) and that no test was reported for PopMNet vs CP-Transformer; note PopMNet is a two-network hierarchical system and MELONS generated vs real graphs did not differ (3.53 vs 3.60), per review-round4-C02 links[MELONS] (partial)
- [X] T034 Relabel Kader & Karmaker and Bhandari & Colton contrary entries directness indirect (reviews) with lead_fix, per review-round4-C02 contrary_reviews and lead decision 3 (contradicts)
- [X] T035 Rewrite C02-R1 revised_text and argument_note per review-round4-C02 claim_wording.r1_revised_text and argument_notes[C02-R1] (lead sheet, structure graph or given form; PopMNet 2.31/2.54 vs 2.41, no test; two whole-song listening studies; PopMNet out of the flat-generator list) (contradicts)
- [X] T036 Correct redteam_response R1-F6 (answer a: fidelity to a given form), R1-F7 (PopMNet-R, no test) and R1-F10 (concession: engine content must respond to position, unchecked), per review-round4-C02 redteam_response_review (partial)
- [X] T037 Log the round-4 fixes (notes "RP-042 round-4 fix") and update quickstart Results (missing)

## Phase 11: Convergence

- [X] T038 Reword the Wang 2024 survey sentence to the authors' claim (significantly outperformed the phrase-labelled baselines on the structural criteria, especially in accompaniment generation), per review-round5-C02 wording_proposals W5 (partial)
- [X] T039 Correct MELONS counterevidence and redteam_response R1-F7: Holm-corrected tests are reported for MELONS against the others and for generated vs real graphs (n.s., covering PopMNet 2.31 vs 2.54); no PopMNet vs CP-Transformer test is reported; align argument_note R1, per review-round5-C02 W6 (contradicts)
- [X] T040 Update stale redteam_response R1-F1 and R1-F5 to the current revised_text (generated lead sheet, generated structure graph or given form; two listening studies), per review-round5-C02 W9 (contradicts)
- [X] T041 Record a round-5 review_response on C02-R1 (answer codes a/b/c/d), wording_log entries with previous wording, and a search-log note "RP-042 round-5 fix"; update quickstart Results (missing)

Note (round 5): results recorded in research.md (the round-5 brief limits writes to tasks.md, research.md and trace.md, so quickstart.md was left unchanged).
