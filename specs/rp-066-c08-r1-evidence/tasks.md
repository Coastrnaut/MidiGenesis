# Tasks: Evidence C08-R1 (RP-066)

**Input**: Design documents from `specs/rp-066-c08-r1-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: RP-066 runs first of the four C08 evidence features; all edit `docs/lab/paper/evidence/literature/C08.json` sequentially.
Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Snapshot the current `docs/lab/paper/evidence/literature/C08.json` to the scratchpad `sk-c08/C08.before-rp066.json` (read-only reference; not in the repository) and confirm the JSON parses
- [X] T002 Confirm `docs/pdf/repro-timetorewire-os2006.pdf` exists and recompute its sha256; compare with `cache_sha256` in `docs/lab/paper/evidence/literature/candidates/scout-repro/C08-R1.json`

## Phase 2: Foundational

- [X] T003 Resolve Polfreman, Sheppard and Dearden 2006 identity via Crossref (DOI 10.1017/S1355771806001543: title, authors, Organised Sound 11(3), pp. 229-242) and OpenAlex (bearer header, `select=` fields); append both queries to `docs/lab/paper/evidence/literature/search-log-C08.jsonl` as {date, source, query, filters, returned, examined, notes}

## Phase 3: User Story 1 - Counted support kept (P1)

**Goal**: three counted direct links unchanged. **Independent test**: quickstart step 1 shows at least `C08-R1 3 3`.

- [X] T004 [US1] In `docs/lab/paper/evidence/literature/C08.json` reason C08-R1, confirm the three existing links (Raffel and Ellis 2016, MusPy arXiv 2008.01951, Partitura arXiv 2206.01071) are unchanged and still `direct` as in `docs/lab/paper/claim-evidence-matrix.csv`; change nothing

## Phase 4: User Story 2 - Candidate verified and merged (P1)

**Goal**: Polfreman et al. verified and merged or dropped. **Independent test**: quickstart step 2.

- [X] T005 [US2] Extract text of `docs/pdf/repro-timetorewire-os2006.pdf` to the scratchpad and read the locator (Sec. 2, p. 231); confirm the finding (generic MIDI files stay loadable when proprietary sequencer data does not); note any discrepancy
- [X] T006 [US2] If T002, T003 and T005 pass: append the candidate to C08-R1 `links` in `docs/lab/paper/evidence/literature/C08.json` with all fields kept, `"revision": 3` (integer), `"merged_from": "scout-repro"`, `directness` "indirect", empty `openalex` filled only with the resolved ID; skip if the work_key or DOI is already present under C08-R1
- [X] T007 [US2] Write one row to `docs/lab/paper/evidence/literature/screening-C08.csv` (work_key, title, year, stage full_text, decision include|exclude, reason, claim_reason C08-R1)

## Phase 5: User Story 3 - Argument note (P2)

**Goal**: note follows only from counted or merged links. **Independent test**: quickstart step 3.

- [X] T008 [US3] Rewrite C08-R1 `argument_note` in `docs/lab/paper/evidence/literature/C08.json`: at most 4 sentences; MIDIfesto shows pervasiveness, MusPy and Partitura show toolkits read it and MusPy writes it, Polfreman et al. (unreviewed) add that generic MIDI outlives proprietary formats; keep the metadata concession unanswered; do not use Polfreman et al. for "toolkits write MIDI"

## Phase 6: Polish

- [X] T009 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-066-c08-r1-evidence/contracts/reason-evidence.md`; confirm reasons C08-R2..R4 are byte-identical to the T001 snapshot
- [X] T010 Record the outcome (links merged or dropped, counts as "counted + merged (unreviewed)") for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001-T003 → US1 (T004) → US2 (T005-T007) → US3 (T008) → T009-T010. RP-067 starts after T009.
Parallel: T002 and T003 [different resources], otherwise sequential (single shared file).

## Implementation strategy

MVP = US1 + US2 (verified merge). US3 follows in the same pass over C08-R1.

## Phase 7: Convergence

- [X] T011 Lead: independently re-review the revision-3 Polfreman et al. link in C08-R1 (identity, locator Sec. 2 p. 231 and p. 241, directness indirect) and rerun `tools/integrate.py` so `docs/lab/paper/claim-evidence-matrix.csv` reflects the verdict per FR-010 (partial) — done: lit/review-round3-C08.json (Polfreman et al. partial, indirect); claim-evidence-matrix.csv row shows independent-review-round3-C08 partial; ledger RP-066 done c984103d

## Phase 8: Convergence

- [X] T012 Apply review-round3-C08.json to C08-R1 in `docs/lab/paper/evidence/literature/C08.json`: reword the Polfreman et al. sentence of the argument_note as context (authors recommend generic MIDI files and expect them to stay usable; an expectation, not a test) and correct the link's entailment so it no longer states an observation; record reviewer verdict partial (not countable) per FR-007, review R1 (contradicts)

## Phase 9: Convergence

- [X] T013 Verify (identity via Crossref/OpenAlex, sha256 of the docs/pdf copy, locator read) and merge Borovik 2026 PianoCoRe (10.5334/tismir.333; Sec 3.3.1, 3.3.6) into C08-R1 `contrary` with `merged_from: "redteam-RP-145"`, `revision: 3`, `review_status: "awaiting re-review"`; answer it in `redteam_response` per RP-145 redteam C08-R1 missed_contrary / FR-007 (missing)
- [X] T014 Verify and merge Long et al. 2026 MusPyExpress (10.48550/arxiv.2608.21678; Sec 1, 3, 4: 212,406/222,820 PDMX files carry expression text MusPy does not parse) into C08-R1 `contrary` per RP-145 redteam C08-R1 missed_contrary (missing)
- [X] T015 Verify and merge Long et al. 2025 PDMX (10.1109/icassp49660.2025.10890217; Sec III.A: MusPy strips dynamics, articulations, lyrics, phrase boundaries) into C08-R1 `contrary` per RP-145 redteam C08-R1 missed_contrary (missing)
- [X] T016 Verify and merge Wang et al. 2026 dual evaluation (10.48550/arxiv.2608.04511; Sec 4.2.1: converter choice dominates notation from identical MIDI) into C08-R1 `contrary` per RP-145 redteam C08-R1 missed_contrary (missing)
- [X] T017 Verify and merge Beyer and Dai 2024 (10.48550/arxiv.2410.00210; Table 3: MuseScore vs Finale on the same performance MIDI) into C08-R1 `contrary`, recording that the input is unquantized performance MIDI per RP-145 redteam C08-R1 missed_contrary (missing)
- [X] T018 Answer the cherry-picking finding (MusPy cited for capability while its group measured its read failures): cite the measured limitation beside the capability claim in the MusPy link `counterevidence`, the argument_note and `redteam_response` per RP-145 redteam C08-R1 cherry_picking (contradicts)
- [X] T019 Correct the overstated MusPy entailment ("shows MIDI's role as an exchange format") and drop "which makes cross-tool inspection practical" from the argument_note per RP-145 redteam C08-R1 overstated_links (contradicts)
- [X] T020 Resolve the directness dispute: relabel MusPy and Partitura for C08-R1 as `indirect` (design statements, no measured exchange fidelity) with a note, and recount direct links (Raffel and Ellis remains direct) per RP-145 redteam C08-R1 directness_disputes / FR-002 (contradicts)
- [X] T021 Record the base-rate answer (every screened measurement of MIDI/MusicXML reads reports loss or divergence; supports are capability statements) in `redteam_response` and the argument_note per RP-145 redteam C08-R1 base_rate_comment (partial)
- [X] T022 Apply verdict "narrow": write `revised_text` limited to the note/timing/tempo event layer read by named toolkits, with meta-information, malformed exports and reader divergence conceded, plus a `wording_log` entry citing RP-145 per RP-145 redteam C08-R1 verdict (partial)
- [X] T023 Answer must_answer (which tools the paper commits to; inspection beyond pitch, onset and tempo is not claimed; the paper has run no MIDI re-import) in `redteam_response` per RP-145 redteam C08-R1 must_answer (missing)
- [X] T024 Log the verification lookups in `lit/search-log-C08.jsonl` and one screening row per merged red-team work in `lit/screening-C08.csv`; validate C08.json parses per FR-008 (missing)

## Phase 10: Convergence

- [X] T025 Correct the Borovik 2026 C08-R1 contrary: only the 208 score MIDI files are MuseScore exports (the 94 zero-duration performance files are not), and the authors call them parsing issues without separating writer from reader fault per review-round4-C08.json contrary_reviews C08-R1 Borovik (partial)
- [X] T026 Reframe the MusPyExpress 2026 and PDMX 2025 C08-R1 contraries as statements by MusPy's own group about reading MusicXML (95.33% counts files containing expression text; no measured failure rate; PDMX content displaced into annotations), weak under R1 per review-round4 contrary_reviews C08-R1 (partial)
- [X] T027 Trim the Beyer and Dai C08-R1 contrary (Table 3) `limitations` so it describes the Table 3 use (performance MIDI, quantization), not the Table 5 reconstruction per review-round4 contrary_reviews C08-R1 Beyer (contradicts)
- [X] T028 Rewrite the C08-R1 argument_note sentence "every measurement of what a reader extracts" with the reviewer's wording (files and converters; MusPy's group states, not measures) per review-round4 argument_notes C08-R1 (contradicts)
- [X] T029 Add `answer_type` (a/b/c/d per the brief legend) to every C08-R1 `redteam_response` item and correct responses that repeat the fixed errors per reconcile brief answer codes / review-round4 redteam_coverage (missing)
- [X] T030 Check every C08-R1 link for `source_url`, `access == "full_text"` and cache_sha256; report gaps per reconcile brief "Never break counting" (partial)
