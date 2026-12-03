# Tasks: Evidence C02-R1 (RP-042)

**Input**: specs/rp-042-c02-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c02-r1-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c02/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C02.json). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [ ] T001 Read the current C02-R1 entry (links, contrary, argument_note, wording_log) and record a pre-merge snapshot (counts: counted 2, direct 0, partial 1) in the scratch file sk-c02/r1-before.json from lit/C02.json
- [ ] T002 [P] Read lit/candidates/scout-music/C02-R1.json and list both candidates with work_key, cache_file, cache_sha256, locator and verdict_proposed in sk-c02/r1-candidates.txt

## Phase 2: Foundational (blocking)

- [ ] T003 Re-read lit/C02.json just before editing, and confirm the lead has said "proceed" and no other writer holds the file (spec: concurrent edit edge case) in lit/C02.json
- [ ] T004 Check for duplicates: compare both candidates (DOIs, arXiv IDs, titles) with all C02-R1 links and contrary entries, and note the MusicFrameworks key rule ("one DataCite-resolving key shared with C01") in sk-c02/r1-candidates.txt

## Phase 3: User Story 1 - three verified links with a direct one (P1)

Goal: C02-R1 reaches at least 3 counted-or-merged verified links, with at least 1 direct, or it gets a
no_direct_search trail.

Independent test: quickstart.md steps 1, 2, 4 and 5.

- [ ] T005 [P] [US1] Verify MusicFrameworks identity: DataCite for 10.5281/zenodo.5574609 and 10.5281/zenodo.5625667, plus OpenAlex W3196954682 (bearer header from the key file, never printed); choose the key and log both lookups in lit/search-log-C02.jsonl
- [ ] T006 [P] [US1] Verify the IJCNN 2021 hierarchical-RNN identity: Crossref 10.1109/ijcnn52387.2021.9533493 plus OpenAlex/arXiv 2102.09794; log it in lit/search-log-C02.jsonl
- [ ] T007 [P] [US1] Compute the sha256 of docs/pdf/arxiv-2109.00663.pdf and docs/pdf/arxiv-2102.09794.pdf, compare them with the scout values (22730e83..., 9f788712...) and record the result in sk-c02/r1-verify.json
- [ ] T008 [US1] Read the MusicFrameworks locators (Sec 4.1 and Table 1, p.4; Sec 4.2, p.5; Sec 4.3, Figs 8-9, pp.5-6) in docs/pdf/arxiv-2109.00663.pdf; check the finding (rated above generation without frameworks; 92% basic-melody following) and the counterevidence (short phrases competitive); decide directness under FR-012 ("whole-song upper layer" plus a flat comparison) in sk-c02/r1-verify.json
- [ ] T009 [US1] Read the IJCNN locators (Abstract, p.1; Sec VI-D and Table V) in docs/pdf/arxiv-2102.09794.pdf; check the compression ratio and the listener ratings (3.32 vs 2.85; 3.42 vs 2.80) and confirm "indirect" (no whole-song layer) in sk-c02/r1-verify.json
- [ ] T010 [US1] Merge each passing candidate into reasons[C02-R1].links, keeping all scout fields and adding "revision": 3, "merged_from": "scout-music" and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}; record the alternative Zenodo DOI in notes, in lit/C02.json
- [ ] T011 [US1] Add one screening row per candidate (stage full_text, decision include/exclude, reason including the verification result, claim_reason C02-R1) to lit/screening-C02.csv
- [ ] T012 [US1] If no direct link survives, run at least 3 new targeted queries (OpenAlex plus Crossref), log them, and write reasons[C02-R1].no_direct_search with at least 6 queries over at least 2 sources in lit/C02.json and lit/search-log-C02.jsonl

## Phase 4: User Story 2 - argument note (P1)

Goal: The note follows only from counted and merged links and concedes the strongest counterevidence.

Independent test: quickstart.md step 3; contract item 4.

- [ ] T013 [US2] Rewrite reasons[C02-R1].argument_note in 4 sentences or fewer:
  1. Joint entailment from Wang 2024, MELONS and the merged links (MusicFrameworks or Hierarchical RNN marked
     provisional). Compose & Embellish is not used as support while it is partial.
  2. Answer: labels or graphs given to flat generators did not help (Jazz Transformer SI15, PopMNet 2.31 vs 2.41,
     Museformer extensions).
  3. Concede that implicit priors (Museformer) also help, and that the evidence is association across trained models.

  Edit lit/C02.json.
- [ ] T014 [US2] Count the sentences and check that every work named in the note is counted (claim-evidence-matrix.csv) or merged in this feature; fix the note if not, in lit/C02.json

## Phase 5: User Story 3 - search recorded (P2)

Independent test: quickstart.md step 5.

- [ ] T015 [US3] Check that every lookup from T005-T012 appears in lit/search-log-C02.jsonl with date, source, query, returned, examined and notes "RP-042", and that both candidates appear in lit/screening-C02.csv

## Phase 6: Polish

- [ ] T016 Validate the JSON (parse), the CSV (constant column count) and the unchanged other reasons (diff against the sk-c02/r1-before.json snapshot) for lit/C02.json and lit/screening-C02.csv
- [ ] T017 Run quickstart.md steps 1-5 and record the counts (counted / merged / partial / dropped) for the lead's report in specs/rp-042-c02-r1-evidence/quickstart.md (results appended under a "Results" heading)

## Dependencies

- Phase 1 → Phase 2 (needs "proceed") → US1 → US2 (the note depends on the merged links) → US3 → Polish.
- Within US1: T005, T006 and T007 run in parallel; T008 and T009 need T007; T010 needs T005-T009; T012 runs only if
  no direct link survives.

## Parallel example

- T005, T006 and T007 (different registries and files) can run together; T002 runs alongside T001.

## Implementation strategy

MVP: US1 (verified merge). Then US2 (note), then US3 (log check). Stop at "implemented, awaiting re-review"; the lead
re-reviews, counts and runs tools/integrate.py.
