# Tasks: Evidence C08-R3 (RP-068)

**Input**: Design documents from `specs/rp-068-c08-r3-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: third of the four C08 evidence features (after RP-067 T009); all edit `docs/lab/paper/evidence/literature/C08.json`
sequentially. Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Snapshot the current `docs/lab/paper/evidence/literature/C08.json` to the scratchpad `sk-c08/C08.before-rp068.json` (read-only reference) and confirm the JSON parses
- [X] T002 Confirm `docs/pdf/repro-napoles-encodingmatters-dlfm2018.pdf` exists and recompute its sha256; compare with `cache_sha256` in `docs/lab/paper/evidence/literature/candidates/scout-repro/C08-R3.json`

## Phase 2: Foundational

- [X] T003 Resolve Nápoles, Vigliensoni and Fujinaga 2018 ("Encoding Matters") identity via Crossref (DOI 10.1145/3273024.3273027: title, authors, DLfM 2018, pp. 69-73) and OpenAlex (bearer header, `select=` fields); append the queries to `docs/lab/paper/evidence/literature/search-log-C08.jsonl` (RP-069 reuses this identity result and logs a pointer, not a repeat query)

## Phase 3: User Story 1 - Counted support kept (P1)

**Goal**: three counted links unchanged. **Independent test**: quickstart step 1 shows `C08-R3 3 2`.

- [X] T004 [US1] In `docs/lab/paper/evidence/literature/C08.json` reason C08-R3, confirm the three links (MusPy and Partitura direct; music21 indirect) and the Foscarin et al. contrary entry are unchanged and match `docs/lab/paper/claim-evidence-matrix.csv`; change nothing; leave `revised_text` unchanged — lead override 2026-12-03: revised_text playback clause dropped and logged in wording_log ("no counted source"); links and contrary unchanged

## Phase 4: User Story 2 - Contrary candidate merged (P1)

**Goal**: "Encoding Matters" verified and merged into `contrary` or dropped. **Independent test**: quickstart step 2.

- [X] T005 [US2] Extract text of `docs/pdf/repro-napoles-encodingmatters-dlfm2018.pdf` to the scratchpad and read the locator (Sec. 3.2-3.3, pp. 71-72, Figs. 3-8); confirm the finding (MusicXML exports of one movement from three programs differ invisibly: unclosed ties, overrun measures, slurs as ties); note any discrepancy
- [X] T006 [US2] If T002, T003 and T005 pass: append the candidate to C08-R3 `contrary` in `docs/lab/paper/evidence/literature/C08.json` with all fields kept, `"revision": 3` (integer), `"merged_from": "scout-repro"`, `directness` "direct", and a `bearing` ("MusicXML can carry notated structure, but whether a file does so faithfully depends on the exporter"); fill empty identity fields only with resolved values; skip if already present under C08-R3
- [X] T007 [US2] Write one row to `docs/lab/paper/evidence/literature/screening-C08.csv` (work_key, title, year, stage full_text, decision include|exclude, reason, claim_reason C08-R3)

## Phase 5: User Story 3 - Argument note (P2)

**Goal**: note follows only from counted or merged works. **Independent test**: quickstart step 3.

- [X] T008 [US3] Rewrite C08-R3 `argument_note` in `docs/lab/paper/evidence/literature/C08.json`: at most 4 sentences; MusPy, Partitura (direct) and music21 (indirect) parse measures, voices, spelling and markings that MIDI lacks; concede "Encoding Matters" (unreviewed): faithful structure depends on the exporter, and Foscarin et al. (many encodings per score) is handled by canonicalising (R4); state the playback clause is a format description attributed to no work — per lead override the note states the playback clause was dropped (no counted work)

## Phase 6: Polish

- [X] T009 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-068-c08-r3-evidence/contracts/reason-evidence.md`; confirm reasons C08-R1, R2 and R4 are byte-identical to the T001 snapshot
- [X] T010 Record the outcome for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

RP-067 T009 → T001-T003 → US1 (T004) → US2 (T005-T007) → US3 (T008) → T009-T010. RP-069 starts after T009.
Parallel: T002 and T003 [different resources], otherwise sequential (single shared file).

## Implementation strategy

MVP = US1 + US2 (verified contrary merge). US3 follows in the same pass over C08-R3.

## Phase 7: Convergence

- [X] T011 Lead: record in the RP-068 spec the 2026-12-03 lead decision that superseded the playback-clause clarification (C08-R3 revised_text now ends at "that MIDI lacks."; wording_log reason "no counted source") so spec and data agree per spec Clarifications / plan VI (contradicts) — done in T017: the spec decision record covers both the drop and its round-3 reversal
- [X] T012 Lead: independently re-review the revision-3 "Encoding Matters" contrary entry in C08-R3 (identity, locator Sec. 3.2-3.3 pp. 71-72, directness direct, bearing) and rerun `tools/integrate.py` so `docs/lab/paper/claim-evidence-matrix.csv` reflects the verdict per FR-010 (partial) — done: lit/review-round3-C08.json contrary_reviews (Encoding Matters 'partly', exporter attribution overstated; fixed in 213f6491); contrary entries are not matrix rows; ledger RP-068 done c984103d

## Phase 8: Convergence

- [X] T013 Restore the playback clause: set C08-R3 revised_text to the reviewer's wording (MusPy, qualitative), correct the R3 note sentence, and append the wording_log line "2026-12-03 RP-068 (lead, round-3 review): playback clause restored; earlier 'no counted source' was false (MusPy)" per review claim_wording, Constitution VI (contradicts)
- [X] T014 Adopt the reviewer's three-sentence revised_claim in `docs/lab/paper/evidence/literature/C08.json` (the "shared subset" wording is contradicted by Encoding Matters) per review claim_wording (contradicts)
- [X] T015 Correct the Encoding Matters contrary entry in C08-R3: bearing names encoder and software (not exporter), locator "Sec. 3.2-3.3 (pp. 70-72), Figs. 3-8" per review contrary_reviews (partial)
- [X] T016 Rewrite the C08-R3 argument_note: MusPy supports the playback clause qualitatively; Encoding Matters concession names encoder and software, unclosed tie as a parser difference; no "unreviewed" per FR-007, review R3 (contradicts)
- [X] T017 Record the reversal of the earlier lead decision in `specs/rp-068-c08-r3-evidence/spec.md` Clarifications per lead message 2026-12-03 (missing)

## Phase 9: Convergence

- [X] T018 Verify (DataCite/OpenAlex identity, sha256 of docs/pdf copy, pp. 106-107 read) and merge Parada-Cabaleiro and Torrente 2020 into C08-R3 `contrary` (Segno, repeat brackets, tremolos lost from Finale MusicXML to MEI/**kern) with `merged_from: "redteam-RP-145"`, `revision: 3`, `review_status: "awaiting re-review"` per RP-145 redteam C08-R3 missed_contrary (missing)
- [X] T019 Merge PDMX 2025 and MusPyExpress 2026 into C08-R3 `contrary` (MusPy, an R3 link, drops MusicXML notation and expression text) per RP-145 redteam C08-R3 missed_contrary (missing)
- [X] T020 Verify SeraEdit (Gao 2026; author R1 manuscript sha256, Sec 3.2) myself and merge it into C08-R3 `contrary` (3/20 valid controls rejected: grace-note dynamics changed in MusicXML export/re-import) per RP-145 redteam C08-R3 missed_contrary (missing)
- [X] T021 Add Beyer and Dai 2024 Table 5 (MusicXML encoding 0.00 error vs MIDI 13.63% durations, stems unrepresentable) as the measured support link for C08-R3 (direct, awaiting re-review) per RP-145 redteam C08-R3 directness_disputes and cherry_picking (missing)
- [X] T022 Answer cherry-picking (all three supports are capability descriptions) and correct the overstated MusPy entailment ("directly states") per RP-145 redteam C08-R3 cherry_picking/overstated_links (contradicts)
- [X] T023 Relabel MusPy and Partitura for C08-R3 as indirect (design statements) with a directness_note, recount per RP-145 redteam C08-R3 directness_disputes / FR-002 (contradicts)
- [X] T024 Record the base-rate answer and apply verdict "narrow" in `revised_text` (format can encode structure; whether a file carries it and a reader keeps it depends on encoder and tool) with a `wording_log` entry per RP-145 redteam C08-R3 base_rate_comment/verdict (partial)
- [X] T025 Answer must_answer: name the MusicXML reader question honestly (the paper has not shown any reader keeps its exported structure; no MusicXML re-import was run) in `redteam_response`; rewrite argument_note (4 sentences or fewer); log searches and screening rows; validate JSON per RP-145 must_answer / FR-007 / FR-008 (missing)

## Phase 10: Convergence

- [X] T026 Correct the Beyer and Dai 2024 C08-R3 link: finding ("Ours" 2.64/0.40/3.72/0.01/1.54 vs MuseScore MIDI 3.04/4.64/13.63/3.41, stems not representable; the 0.00 row is the reference), entailment (fewer duration and staff errors, not none), limitations and locator; add `source_url` https://arxiv.org/pdf/2410.00210 per review-round4-C08.json links C08-R3 Beyer (contradicts)
- [X] T027 Rewrite C08-R3 `revised_text` ("with far fewer duration and staff errors than MIDI") and the Beyer sentence of the argument_note per review-round4 argument_notes C08-R3 (1) (contradicts)
- [X] T028 Correct the MusicXML export code facts in the C08-R3 argument_note and must_answer response from src/export/package.cpp: listed drops (percussion, dynamics, controllers, legato, overlaps, sub-1/32 timing); unlisted silent drops (tempo changes after tick 0, key changes, within-chord duration differences, duplicate pitches deduplicated); checkMusicXmlStructure runs only in the MCP export tool and tests per review-round4 argument_notes C08-R3 (2) (contradicts)
- [X] T029 Reword the Parada-Cabaleiro and Torrente bearing to "standard converters lost" (some losses are **kern format limits) per review-round4 contrary_reviews C08-R3 Parada (partial)
- [X] T030 Correct the C08-R3 cherry_picking/directness responses (support survives in weaker form) and add `answer_type` codes to all C08-R3 `redteam_response` items; add a `wording_log` entry and validate C08.json per review-round4 redteam_coverage (1)-(2) / FR-007 / FR-008 (partial)

## Phase 11: Convergence (review round 5)

- [X] T031 Name the comparison in the C08-R3 Beyer and Dai link counterevidence: "Octuple (MIDI-like) tokens lost far more than the MusicXML-derived tokenization (17.51% duration, 16.34% staff)" after re-reading Table 5 p. 5; add a `review_response` item with `answer_type` and a `wording_log` entry with the previous wording per review-round5-C08.json wording_proposals reasons[C08-R3] / FR-007 (partial)
