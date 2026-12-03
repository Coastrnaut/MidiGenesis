# Tasks: Evidence C19-R1 (RP-110)

**Input**: specs/rp-110-c19-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c19-r1-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c19/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C19.json). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Read the current C19-R1 entry (links, contrary, note, argument_note) and write a pre-merge snapshot of all four reasons and claim-level fields (C19-R1 counted 2, direct 0; Foscarin partial, not counted) to sk-c19/before-rp110.json from lit/C19.json
- [X] T002 [P] List the 2 candidates from lit/candidates/scout-eval/C19-R1.json with work_key, cache_file, cache_sha256, locator, verdict_proposed and directness in sk-c19/r1-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Re-read lit/C19.json just before editing; confirm the lead has said "proceed" and that only C19-R1 will be touched (spec: concurrent-edit edge case) in lit/C19.json
- [X] T004 Check for duplicates: compare each candidate's DOI, arXiv ID and title with every C19-R1 link and contrary entry; record that Souza et al. 2019 WORKS (arXiv 1910.04223) is the same study as doi:10.1002/cpe.6544, in sk-c19/r1-candidates.txt

## Phase 3: User Story 1 - C19-R1 reaches three verified links (P1)

Goal: C19-R1 gains verified links beside Miles et al. and Missier et al.

Independent test: quickstart.md steps 1, 2, 4 and 7.

- [X] T005 [P] [US1] Verify identity of Souza et al. (Crossref 10.1002/cpe.6544; OpenAlex W3090519803, bearer header from the key file, never printed) and Morreale et al. (arXiv 2510.08062; OpenAlex W4416401403, check for a published twin); log each lookup with notes starting "RP-110" in lit/search-log-C19.jsonl
- [X] T006 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2010.00330.pdf (f147a3e9...) and docs/pdf/arxiv-2510.08062.pdf (f1a7c372...) and record the comparison in specs/rp-110-c19-r1-evidence/verification.md
- [X] T007 [US1] Read Souza et al. Abstract, Sec. 2 and Table 1 (pp. 3-6) and Sec. 5 (pp. 12-14) in docs/pdf/arxiv-2010.00330.pdf; confirm backward/forward provenance queries, 393 nodes / 946 GPUs and the under-1% overhead; record in specs/rp-110-c19-r1-evidence/verification.md
- [X] T008 [US1] Read Morreale et al. Abstract, Sec. 2 (p. 2) and Sec. 3 (pp. 3-4) in docs/pdf/arxiv-2510.08062.pdf; decide eligibility against the worker brief's opinion-only exclusion (research R3) and record the decision, directness "indirect" (not measured) and music_domain true in specs/rp-110-c19-r1-evidence/verification.md
- [X] T009 [US1] Merge each passing candidate into reasons[C19-R1].links keeping all scout fields and adding "revision": 3, "merged_from": "scout-eval", "music_domain" (Souza false, Morreale true) and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}; relabel Morreale directness to "indirect" with the reason in verification.notes, in lit/C19.json
- [X] T010 [US1] Add one screening row per candidate (columns work_key,title,year,stage,decision,reason,claim_reason; stage full_text; reason starting "RP-110:" with the verification result; claim_reason C19-R1), including any drop, to lit/screening-C19.csv

## Phase 4: User Story 2 - The missing direct link is shown, not hidden (P1)

Goal: either a link measured on music exists, or a one-line `no_direct_search` with a logged trail.

Independent test: quickstart.md steps 1 and 5; contract item 3.

- [X] T011 [US2] Run at least 6 new queries over OpenAlex and Crossref (research R4 list), examine the top results for a lawfully readable study that measures provenance tracing on music, and append one line per query {date, source, query, filters, returned, examined, notes "RP-110: ..."} to lit/search-log-C19.jsonl
- [X] T012 [US2] If T011 finds a qualifying open-access study, verify it as in T005-T008 and merge it with "revision": 3, merged_from "rp-110-search", music_domain true and directness "direct" (FR-004); otherwise add the one-line string reasons[C19-R1].no_direct_search summarising the queries, sources and date, in lit/C19.json
- [X] T013 [US2] Add screening rows for any study examined in full text during T011 (include or exclude with reason starting "RP-110:") to lit/screening-C19.csv

## Phase 5: User Story 3 - The strongest counterevidence is conceded (P1)

Goal: the note states the joint entailment and concedes the non-music, after-the-fact limits.

Independent test: quickstart.md step 3; contract item 4.

- [X] T014 [US3] Rewrite reasons[C19-R1].argument_note in 4 sentences or fewer (research R5): (1) Miles et al., Missier et al. and, if merged, Souza et al.; (2) Morreale et al. if merged, as an argument; (3) Foscarin et al. only as the limit; (4) concession that all counted and merged evidence is non-music or unmeasured, answered by recording provenance at edit time; create argument_note_revision = 4, in lit/C19.json
- [X] T015 [US3] Count the note's sentences and check that every work it names is counted (claim-evidence-matrix.csv) or merged by this feature; fix if not, in lit/C19.json

## Phase 6: Polish

- [X] T016 Check that every lookup and query from T005-T013 appears in lit/search-log-C19.jsonl and every candidate in lit/screening-C19.csv
- [X] T017 Validate the JSON (parse), the CSV (7 columns on every row) and the unchanged other reasons and claim-level fields (diff against sk-c19/before-rp110.json) for lit/C19.json and lit/screening-C19.csv
- [X] T018 Run quickstart.md steps 1-7 and append the counts ("counted 2 + merged pending M", dropped, direct state, whether SC-002 was met) under a "Results" heading in specs/rp-110-c19-r1-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (needs "proceed") → US1 → US2 → US3 (the note depends on all merges and the direct-search outcome) → Polish.
- Within US1: T005 and T006 in parallel; T007-T008 need T006; T009 needs T005-T008.
- US2's T011 can run in parallel with US1's T005-T008 (different registries); T012 needs T011 and T009.

## Parallel example

- T005, T006 and T011 touch different sources or files and can run together.

## Implementation strategy

MVP: US1 (verified merges). Then US2 (direct search or `no_direct_search`) and US3 (note). Stop at "implemented,
awaiting re-review"; the lead re-reviews, counts and runs tools/integrate.py.

## Phase 7: Convergence

- [ ] T019 When the OpenAlex search budget resets, repeat the 6 RP-110 direct-link queries on OpenAlex, append them to lit/search-log-C19.jsonl, and update reasons[C19-R1].no_direct_search (or merge a qualifying music study) per FR-009 (partial: the queries ran on Crossref and DataCite because OpenAlex returned HTTP 429)
