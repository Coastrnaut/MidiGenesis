# Tasks: Evidence C19-R3 (RP-112)

**Input**: specs/rp-112-c19-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c19-r3-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c19/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C19.json). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [ ] T001 Write a pre-merge snapshot of all four reasons and claim-level fields (C19-R3 counted 3, direct 1 Agnew et al.; contrary Longpre et al., Agnew et al.) to sk-c19/before-rp112.json from lit/C19.json
- [ ] T002 [P] List the 2 candidates from lit/candidates/scout-eval/C19-R3.json with work_key, cache_file, cache_sha256, locator, verdict_proposed and directness in sk-c19/r3-candidates.txt

## Phase 2: Foundational (blocking)

- [ ] T003 Re-read lit/C19.json just before editing; confirm the lead has said "proceed" and that only C19-R3 will be touched, in lit/C19.json
- [ ] T004 Check for duplicates: compare each candidate's DOI, arXiv ID and title with every C19-R3 link and contrary entry; log the result in sk-c19/r3-candidates.txt

## Phase 3: User Story 1 - C19-R3 gains a music-community analysis and a second documentation audit (P1)

Goal: verified links from Stober and Dornis (legal analysis, music venue) and Bandy and Vincent (text-corpus audit).

Independent test: quickstart.md steps 1, 2, 4 and 7.

- [ ] T005 [P] [US1] Verify identity of Stober and Dornis (Crossref 10.5334/tismir.258; OpenAlex W4414836178; arXiv 2502.15858 recorded) and Bandy and Vincent (arXiv 2105.05241; OpenAlex W3191483612; NeurIPS Datasets and Benchmarks twin looked up and recorded); log each lookup with notes starting "RP-112" in lit/search-log-C19.jsonl
- [ ] T006 [P] [US1] Recompute sha256 of docs/pdf/tismir258-copyright.pdf (031ce5af...) and docs/pdf/arxiv-2105.05241.pdf (7f8c4367...) and record the comparison in specs/rp-112-c19-r3-evidence/verification.md
- [ ] T007 [US1] Read Stober and Dornis Sec. 3.3.3 and the opening of Sec. 4 (p. 617); decide eligibility (reasoned legal analysis with cited law versus opinion only), word the finding as the authors' argument, set directness "indirect" (argued, not measured; relabelled from the scout's "direct") and music_domain true; record in specs/rp-112-c19-r3-evidence/verification.md
- [ ] T008 [US1] Read Bandy and Vincent Abstract, Sec. 4.2 (pp. 6-7) and Sec. 4.3 (p. 10); confirm 7,185 unique books among 11,038 files and the copyright-notice finding; record in specs/rp-112-c19-r3-evidence/verification.md
- [ ] T009 [US1] Merge each passing candidate into reasons[C19-R3].links keeping all scout fields and adding "revision": 3, "merged_from": "scout-eval", "music_domain" (Stober and Dornis true; Bandy and Vincent false) and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}; record the directness relabel in verification.notes, in lit/C19.json
- [ ] T010 [US1] Add one screening row per candidate (7 columns; stage full_text; reason starting "RP-112:"; claim_reason C19-R3), including any drop, to lit/screening-C19.csv

## Phase 4: User Story 2 - The unreliability of licence metadata is conceded (P1)

Goal: the note states the joint entailment and concedes that metadata documents origins only when present and verified.

Independent test: quickstart.md step 3; contract item 4.

- [ ] T011 [US2] Rewrite reasons[C19-R3].argument_note in 4 sentences or fewer (research R4): proposal (Gebru et al.) and argument (Stober and Dornis, if merged); audits (Longpre et al., Bandy and Vincent if merged, Agnew et al. with Lakh MIDI); concession (missing, wrong or inherited metadata; a third of music datasets likely infringing); transfer limit (datasets and training data, not per-reference records); create argument_note_revision = 4, in lit/C19.json
- [ ] T012 [US2] Count the note's sentences and check that every work it names is counted (claim-evidence-matrix.csv) or merged by this feature; fix if not, in lit/C19.json

## Phase 5: Polish

- [ ] T013 Check that every lookup from T005-T010 appears in lit/search-log-C19.jsonl and every candidate in lit/screening-C19.csv
- [ ] T014 Validate the JSON (parse), the CSV (7 columns on every row) and the unchanged other reasons and claim-level fields (diff against sk-c19/before-rp112.json) for lit/C19.json and lit/screening-C19.csv
- [ ] T015 Run quickstart.md steps 1-7 and append the counts ("counted 3 + merged pending M", dropped) and the ledger baseline mismatch (2/0 versus 3/1) for the lead under a "Results" heading in specs/rp-112-c19-r3-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (needs "proceed") → US1 → US2 (the note depends on the merges) → Polish.
- Within US1: T005 and T006 in parallel; T007-T008 need T006; T009 needs T005-T008.

## Parallel example

- T005 and T006 touch different sources and files and can run together.

## Implementation strategy

MVP: US1 (verified merges). Then US2 (note). Stop at "implemented, awaiting re-review"; the lead re-reviews, counts and
runs tools/integrate.py.
