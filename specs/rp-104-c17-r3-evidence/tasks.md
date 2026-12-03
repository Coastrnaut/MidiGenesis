# Tasks: Evidence C17-R3 (RP-104)

**Input**: Design documents from `specs/rp-104-c17-r3-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only. Start after the lead's "proceed" and after RP-103 has written `docs/lab/paper/lit/C17.json`
(single writer, order RP-102 → RP-105).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-104-c17-r3-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c17/`.

## Phase 1: Setup

- [X] T001 Back up `docs/lab/paper/lit/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv` to `sk-c17/backup-rp104/` and record their sha256
- [X] T002 Re-read the current C17-R3 object in `docs/lab/paper/lit/C17.json` and list `links`, `contrary` and `dropped_links` work keys and directness in `sk-c17/rp104-existing.txt`

## Phase 2: Foundational

- [X] T003 Load the 7 entries of `docs/lab/paper/lit/candidates/scout-hci/C17-R3.json` (links) and `lit/candidates/scout-music/C17-R3.json`; skip any already present (any key, preprint/published twin) and log the skip in `docs/lab/paper/lit/screening-C17.csv`
- [X] T004 Create `specs/rp-104-c17-r3-evidence/trace.md` with header `| target (work_key / field) | old | new | source |`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: verified supports in `links` with directness per research D2, de Clercq in `contrary`, each with `revision: 3`, `merged_from`, `music_domain`; failures dropped and logged.
**Independent test**: quickstart steps 1, 3, 4, 6.

- [X] T005 [P] [US1] Verify identity of arxiv:2210.02829 (OpenAlex W4303647705; look for a published ISMIR 2022 version) and arxiv:2010.05388 (OpenAlex W4287643030; ISMIR 2020) via OpenAlex; record in `sk-c17/rp104-verify.json`
- [X] T006 [P] [US1] Verify identity of doi:10.30535/mto.17.1.8, doi:10.30535/mto.28.3.8, doi:10.30535/mto.23.3.4 via Crossref and OpenAlex; record in `sk-c17/rp104-verify.json`
- [X] T007 [P] [US1] Resolve doi:10.5281/zenodo.5625667 and doi:10.5281/zenodo.5574609 (C01-R1 key) in DataCite, plus OpenAlex W3196954682 and arXiv 2109.00663; decide the key per research D4; record in `sk-c17/rp104-verify.json`
- [X] T008 [P] [US1] Verify identity of arxiv:2209.00291 (OpenAlex W4294530677); record in `sk-c17/rp104-verify.json`
- [X] T009 [US1] Hash the 7 cached PDFs in `docs/pdf/` (`arxiv-2210.02829.pdf`, `arxiv-2010.05388.pdf`, `mto-temperley2011-cadential-iv.pdf`, `arxiv-2109.00663.pdf`, `mto-nobile2022-teleology.pdf`, `arxiv-2209.00291.pdf`, `mto-declercq2017-ambiguity.pdf`; fallback `out/paper-cache`); compare with scout `cache_sha256`; re-fetch once on mismatch (arXiv >= 3 s, 60 s on 429); record in `sk-c17/rp104-verify.json`
- [X] T010 [US1] Read each locator (Tan: Sec 5 Table 2, Sec 6 Table 3, Fig. 7; Huang: Sec 4.2, Sec 5.2; Temperley: paras 2.4, 2.8, 3.1-3.4; Dai 2021: Sec 4.2; Nobile: paras 0.1, 1.1-1.2, 3.12, note 8; Dahale: Abstract, Sec 1, Sec 4.4 Table 1; de Clercq: paras 1.2-1.5); confirm or correct findings (<= 2 sentences, quotes < 15 words); apply the AI Song Contest why-test (research D6); record in `sk-c17/rp104-verify.json`
- [X] T011 [US1] Merge each verified support into C17-R3 `links` in `docs/lab/paper/lit/C17.json`: all scout fields, `directness` per research D2 (Tan direct, Dai 2021 direct, Temperley/Nobile/Dahale/Huang indirect), `"revision": 3`, `"merged_from": "scout-hci"` or `"scout-music"`, `"music_domain": true`, `verification`, `"review_status": "awaiting re-review"`; limiting findings stay in each item's `counterevidence`
- [X] T012 [US1] Merge de Clercq 2017 into C17-R3 `contrary` with `bearing` (cited agreement figures; `limitations` says they are cited), `"revision": 3`, `"merged_from": "scout-music"`, `"music_domain": true`, `verification`, `"review_status": "awaiting re-review"`
- [X] T013 [US1] Append one row per decision (7) to `docs/lab/paper/lit/screening-C17.csv` (`claim_reason` C17-R3); add trace rows for each merge, the Temperley directness override and the Dai 2021 key decision in `specs/rp-104-c17-r3-evidence/trace.md`

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note concedes the null listener result and boundary ambiguity; Dannenberg-lab non-independence stated.
**Independent test**: quickstart step 5.

- [X] T014 [US2] Rewrite C17-R3 `argument_note` in `docs/lab/paper/lit/C17.json` in at most 4 sentences per research D8 (merged items marked "(pending re-review)"); append a "Revision 3: ..." sentence to the reason `note`; trace both in `trace.md`

## Phase 5: User Story 3 - Directness aligned (P2)

**Goal**: Chang et al. reads `indirect` (matrix).
**Independent test**: quickstart step 2.

- [X] T015 [US3] Set `directness` of arxiv:2108.05064 to `indirect` in C17-R3 of `docs/lab/paper/lit/C17.json`; trace row (source: `claim-evidence-matrix.csv`, independent-review-4)

## Phase 6: Polish

- [X] T016 Log the identity lookups of T005-T008 in `docs/lab/paper/lit/search-log-C17.jsonl` with notes tag `RP-104 identity`
- [X] T017 Validate `docs/lab/paper/lit/C17.json` parses and run all quickstart checks in `specs/rp-104-c17-r3-evidence/quickstart.md`
- [X] T018 Record status "implemented, awaiting re-review", "counted 3 + merged pending M", the Dai 2021 C01/C17 key note, the stale RP-104 ledger baseline (2/0 vs matrix 3/1) and the open reviewer checklist in the converge section of `specs/rp-104-c17-r3-evidence/tasks.md`

## Dependencies

- Phase 1 → Phase 2 → US1 → US2 (note cites merged items) → US3 (same file) → Polish. RP-103 must finish its C17.json writes first.
- T005-T008 in parallel; T009-T013 sequential.

## Parallel example

- T005, T006, T007 and T008 (identity lookups) together.

## Implementation strategy

MVP = US1 (verified merges). Then US2 note, US3 alignment, polish. Stop and report on any identity or locator failure instead of guessing.

## Phase 7: Convergence

- [X] T019 Record the closing status in this file: "implemented, awaiting re-review", "counted 3 + merged pending 6", the Dai 2021 key and alias, the AI Song Contest drop, the RP-104 ledger baseline (2/0 vs matrix 3/1, lead fixes) and the open reviewer checklist per FR-010 and SC-002 (missing)

## Status (2026-12-03)

- Implemented, awaiting re-review. C17-R3: counted 3 + merged pending 6 (links: Tan et al. 2022 direct, Dai et al.
  2021 direct, Temperley 2011, Nobile 2022, Dahale et al. 2022 indirect; contrary: de Clercq 2017).
- Dai et al. 2021 keyed `doi:10.5281/zenodo.5574609` as in C01/C02; scout key `doi:10.5281/zenodo.5625667` recorded as
  an alias (both Zenodo records are the same ISMIR 2021 paper).
- AI Song Contest (arXiv 2010.05388) not merged: its latent-space bridging is not two-sided seam generation and has no
  fit measurement; it may suit C17-R1 (lead decides).
- Chang et al. aligned to `indirect` (matrix). Ledger baseline for RP-104 (2/0) is stale against the matrix (3/1); the
  lead fixes it.
- OpenAlex daily budget ran out after the identity lookups; published-version checks used DataCite.
- Reviewer checklist `checklists/evidence.md` left open. No ledger, git or argument-map writes.
