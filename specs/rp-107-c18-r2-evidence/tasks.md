# Tasks: Evidence C18-R2 (RP-107)

**Input**: specs/rp-107-c18-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C18.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c18/

## Phase 1: Setup
- [ ] T001 Create the scratch subdir sk-c18/r2/ for extracted PDF text and registry responses (never inside the repo)

## Phase 2: Foundational
- [ ] T002 After "proceed", re-read lit/C18.json and save a snapshot of reason C18-R2 (links: Meredith 2023, Krause et al. 2021, Janssen et al. 2015; contrary: Krause et al., Meredith; argument_note) to sk-c18/r2/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: Savage and Atkinson 2015 and Baker and Müllensiefen 2017 verified and merged into C18-R2.links, or dropped with logged reasons.
Independent test: quickstart.md steps 1-3.
- [ ] T003 [P] [US1] Identity via Crossref (User-Agent `MidiGenesis-research/0.1`) for 10.3389/fpsyg.2017.00662: title "Perception of Leitmotives in Richard Wagner's Der Ring des Nibelungen", authors Baker; Müllensiefen, 2017, Frontiers in Psychology 8:662; one line in lit/search-log-C18.jsonl with notes starting "RP-107"
- [ ] T004 [P] [US1] Identity via OpenAlex (bearer header from C:/GIT/MidiGenesis/openalex_key, never printed) and DOI resolution of 10.5281/zenodo.1417134 and record 1417135: title "Automatic Tune Family Identification by Musical Sequence Alignment", authors Savage; Atkinson, ISMIR 2015 pp. 162-168; log each call in lit/search-log-C18.jsonl tagged "RP-107"
- [ ] T005 [P] [US1] Recompute sha256 and compare: docs/pdf/baker2017-fpsyg-leitmotives.pdf = e251e29217f22d4a4df1e0e7b1b1778eb3d846457856076acf99cd5bc10a24a7; docs/pdf/savage2015-ismir-tunefamily.pdf = 3b079a10ebfadebac8d947ad72f9b4af86ea1a2b75f6a3981083542a5b276288
- [ ] T006 [US1] Extract text with pdftotext into sk-c18/r2/ and read the locators: Baker Abstract, Sec 2 Methods (Exp. I N=100, Exp. II N=31), Sec 3 Models I-III and Tables 3-4 (pp. 4-7): recognition predictors and about 68-70% model accuracy; Savage Abstract, Table 1 and Sec 4 (pp. 165-167): 26 tunes, four families, 22/26 correct at the best setting chosen on the same data. Correct findings if needed (<= 2 sentences, quotes < 15 words)
- [ ] T007 [US1] Duplicate check of both work_keys, DOIs and titles against all C18-R2 links and contrary items (Janssen et al. ISMIR 2015 is a different paper)
- [ ] T008 [US1] Merge the verified works into C18-R2.links keeping every candidate field, with "revision": 3, "merged_from": "scout-theory", "music_domain": true, "verified" {identity, hash_match, locator_read, date}; Savage "directness": "direct"; Baker "directness": "indirect" (scout value "direct" noted in verified) with its limits kept in counterevidence; Savage's finding states the in-sample selection; no review verdict
- [ ] T009 [US1] For any candidate failing T003-T007, do not merge; record the reason for T012

## Phase 4: User Story 2 - Argument note follows from counted and merged evidence (P2)
Goal: minimal edit to C18-R2.argument_note, at most 4 sentences, concessions kept.
Independent test: quickstart.md step 4.
- [ ] T010 [US2] Revise C18-R2.argument_note in lit/C18.json per research.md D5: add Savage and Atkinson beside Janssen et al. and Meredith (variants across separate folk pieces), Baker and Müllensiefen for listener recognition with error and expertise dependence; keep the conceded confound, pitch-shift and rare-transformation results and the conclusion (symbolic, transformation-aware, error reported)
- [ ] T011 [US2] Check the note names only C18-R2 links or contrary items and has <= 4 sentences

## Phase 5: Logging (P1, part of FR-005)
- [ ] T012 [US1] Append one screening row per work (2) to lit/screening-C18.csv: stage=full_text, decision include|exclude, reason, claim_reason=C18-R2
- [ ] T013 [US1] Confirm every T003-T004 registry call has a line in lit/search-log-C18.jsonl tagged "RP-107"

## Phase 6: Polish
- [ ] T014 Run quickstart.md steps 1-6 and fix any failure in the three lit files only
- [ ] T015 Validate lit/C18.json parses; C18-R2 still has its 3 counted links and 1 direct; report "counted 3 + merged pending M" and status "implemented, awaiting re-review" (no ledger edit)

## Dependencies
T001 → T002 → T003, T004, T005 (parallel) → T006 → T007 → T008/T009 → T010 → T011 → T012 → T013 → T014 → T015.
US2 depends on US1's merge decisions. Siblings RP-106, RP-108, RP-109 edit other reasons of lit/C18.json: write
sequentially, re-reading the file before each write.

## Parallel example
T003 (Crossref), T004 (OpenAlex/DOI) and T005 (hashes) touch different resources and can run together.

## Implementation strategy
MVP = US1 (verified merges); then the note (US2); logging and polish close the feature.
