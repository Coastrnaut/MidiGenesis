# Tasks: Evidence C02-R3 (RP-044)

**Input**: specs/rp-044-c02-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c02-r3-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in `sk-c02/`.

**Tests**: none requested. **Gate**: Phases 2+ start only after "proceed". No git writes.

## Phase 1: Setup

- [X] T001 Snapshot reasons[C02-R3] to sk-c02/r3-before.json from lit/C02.json
- [X] T002 [P] List the 3 candidates (2 scout-theory, 1 scout-hci) with key, cache_file, sha256 and locator in sk-c02/r3-candidates.txt from lit/candidates/scout-theory/C02-R3.json and lit/candidates/scout-hci/C02-R3.json

## Phase 2: Foundational

- [X] T003 Confirm "proceed", re-read the file, and check for duplicates of the 3 candidates against the C02-R3 links and contrary entries in lit/C02.json

## Phase 3: User Story 1 - clause (a) gains independent evidence (P1)

Goal: Up to 3 verified links are merged as clause-a support, each naming its corpus.

Independent test: quickstart.md steps 1, 2 and 4.

- [X] T004 [P] [US1] Identity of doi:10.5281/zenodo.4245421 (DataCite and OpenAlex; ISMIR 2020 proceedings) logged in lit/search-log-C02.jsonl
- [X] T005 [P] [US1] Identity of doi:10.1080/09298215.2017.1367010 (Crossref and OpenAlex; JNMR 47(1):29-52), plus the McGill repository record's public access, logged in lit/search-log-C02.jsonl
- [X] T006 [P] [US1] Identity of doi:10.1525/mp.2014.31.5.397 (Crossref and OpenAlex): record the Crossref issued date against volume 31(5) per the clarification (year follows the volume, discrepancy noted), plus the repository's public access; log it in lit/search-log-C02.jsonl
- [X] T007 [P] [US1] Compute the sha256 of docs/pdf/vankranenburg2020-ismir-boundary.pdf, docs/pdf/sears2017-jnmr-cadence-am.pdf and docs/pdf/sears2014-perceiving-cadence-mcgill.pdf and compare it with 3dfd0edd..., f7351284... and 47e3c6b1... in sk-c02/r3-verify.json
- [X] T008 [US1] Read the van Kranenburg locators (Sec 3 data; the rules and feature-importance results) and check the finding: rhythm features beat pitch; the top rule is a long note (at least 1.25 beats) followed by a shorter one at a measure-completing position. Directness: direct for clause a. Record in sk-c02/r3-verify.json
- [X] T009 [US1] Read the Sears 2018 locators (Abstract; Sec 5 Methods, 50 Haydn expositions, 245 cadences; results) and check the finding (terminal events more predictable, ordered by cadence strength, then a drop). Directness: direct for clause a. Record in sk-c02/r3-verify.json
- [X] T010 [US1] Read the Sears 2014 locators (Results: cadence categories, Fig 3, p.405 or the mapped page in the accepted manuscript) and check the finding (completion ratings by category; 85% agreement for PAC). Directness: indirect (perception), clause a only, if the "because" test passes. Record in sk-c02/r3-verify.json
- [X] T011 [US1] Merge the passing candidates into reasons[C02-R3].links with all scout fields, "revision": 3, "merged_from" (scout-theory or scout-hci), a verification block, an entailment starting "Clause a:", limitations naming the corpus or stimuli ("not pop song generation"), and "version": "accepted manuscript" for repository copies, in lit/C02.json
- [X] T012 [US1] Add 3 screening rows (claim_reason C02-R3) in lit/screening-C02.csv

## Phase 4: User Story 2 - argument note attributes clauses correctly (P1)

Independent test: quickstart.md step 3.

- [X] T013 [US2] Rewrite reasons[C02-R3].argument_note in 4 sentences or fewer:
  1. Clause a: Dai 2020 on POP909, plus the merged corpora and perception study (provisional).
  2. Clause b: Dai, Yu and Dannenberg 2022.
  3. Clause c: Naruse et al. 2022 alone (adversarial review C4).
  4. Concede one generator study, listeners identifying boundaries less often than in real songs, the
     "pasting into a template" caveat and untested harmony-frame causation.

  Edit lit/C02.json.
- [X] T014 [US2] Count the sentences and check that each named work is counted or merged here, in lit/C02.json

## Phase 5: User Story 3 - round recorded (P2)

- [X] T015 [US3] Check that all lookups (notes "RP-044") are in lit/search-log-C02.jsonl and all 3 candidates are in lit/screening-C02.csv

## Phase 6: Polish

- [X] T016 Validate the JSON parse, the CSV columns and the unchanged other reasons (against sk-c02/r3-before.json) for lit/C02.json
- [X] T017 Run quickstart.md steps 1-4 and append results under "Results" in specs/rp-044-c02-r3-evidence/quickstart.md

## Dependencies

- Setup → Foundational ("proceed") → US1 → US2 → US3 → Polish.
- T004-T007 run in parallel; T008-T010 need T007; T011 needs T004-T010.
- US2 (the clause-c attribution) is required even if no candidate is merged.

## Implementation strategy

MVP is US1 plus the US2 attribution fix. End state: "implemented, awaiting re-review".

## Implementation notes (2026-12-03, Phase B)

- All 3 candidates verified (DataCite/Crossref plus OpenAlex; sha256 match in docs/pdf; locators read) and merged with "revision": 3, "merged_from" (scout-theory, scout-hci), "music_domain": true. An identity_note field records the registry lookups.
- Directness: van Kranenburg 2020 and Sears 2017 direct for clause (a) only (corpus); Sears 2014 indirect (perception).
- Sears 2017 limitation added: cadences are annotated a priori at phrase endings, so the study shows that cadential endings are distinctive, not how often boundaries carry cadences.
- The 85% figure of Sears 2014 is confirmed on pp.407-408 (not the partial eta squared .85 on p.405).
- Note attributes the explicit-timeline clause to Naruse et al. alone (review C4).
- Reviewer checklist checklists/evidence.md left open (lead decision).

## Phase 7: Convergence

- [X] T018 Relabel Naruse 2022 and Dai, Yu and Dannenberg 2022 "directness": "direct" with "lead_fix": "directness per music-claim rule (lead, round 3)" in lit/C02.json per the lead's music-claim rule (contradicts)
- [X] T019 Mark Sears et al. 2017 partial (context, not support) and rewrite its counterevidence: cello terminal events in cadential contexts were less predictable than non-cadential ones, and half-cadence terminal events were no more predictable than any root-position dominant; narrow the finding to some voices and categories, in lit/C02.json per review-round3-C02 links[Sears 2017] (contradicts)
- [X] T020 Correct van Kranenburg 2020: the quoted rules are the MTC (Dutch folk) set; long notes only (not cadential harmony); rests explain about 30% of boundaries in MTC and ESSEN; rhythm beats pitch in all three corpora, in lit/C02.json per review-round3-C02 links[van Kranenburg] (partial)
- [X] T021 Add to Sears 2014 that musicians and nonmusicians differed for half and evaded cadences (40 listeners, 50 Mozart excerpts) in lit/C02.json per review-round3-C02 links[Sears 2014] (partial)
- [X] T022 Reword reasons[C02-R3].argument_note with the reviewer's text (replace "three merged studies ... beyond pop"; Sears 2017 as context; clause (b) rests on Dai 2022 alone and clause (c) on Naruse alone) in lit/C02.json per review-round3-C02 argument_notes[C02-R3] (contradicts)
- [X] T023 Log the round-3 fixes (notes "RP-044 round-3 fix") in lit/search-log-C02.jsonl and update quickstart Results per FR-008 (missing)

## Phase 8: Convergence

- [X] T024 Narrow reasons[C02-R3].revised_text: clause (a) cadential harmony limited to pop; clause (b) "one VAE generator without position information did not reproduce this marking"; log it in wording_log, per redteam-C02.json (RP-139) reasons[R3].proposed_wording and lead rule 1 (partial)
- [X] T025 State in the Dai, Yu and Dannenberg 2022 link that the phrase-position analysis covers one contrastive VAE with 4- and 8-bar phrases (Music Transformer not analysed for phrase-end marking), per reasons[R3].audit.overstated_links (partial)
- [X] T026 Record reasons[C02-R3].redteam_response (verdict stands; overstatement narrowed; base rate; Cenkerová) and answer the must_answer (replication of clauses b and c; beyond pop) (missing)
- [X] T027 Log the reconciliation (notes "RP-044 red-team RP-139") in lit/search-log-C02.jsonl and update quickstart Results (missing)

## Phase 9: Convergence

- [X] T028 Correct Dai, Yu and Dannenberg 2022 entailment and limitations: the measured marking is the melodic tonic (and scale-degree entropy), and the VAE's fixed-length outputs were assumed to be phrases, per review-round4-C02 links[Dai 2022] (contradicts)
- [X] T029 Reword C02-R3 clause (b) to "one VAE generator, whose fixed-length outputs were treated as phrases, placed the melodic tonic at phrase ends no more often than elsewhere (20-21% vs 35% in real phrases)" and update argument_note, per claim_wording.r3_revised_text (contradicts)
- [X] T030 Update redteam_response R3-F1 (predicate fixed) and recode R3-F5 from a to c, and log "RP-044 round-4 fix" with quickstart Results, per redteam_response_review (partial)

## Phase 10: Convergence

- [X] T031 Rewrite C02-R3 revised_text clause (c): Naruse's timeline let listeners locate boundaries at the designated positions and end pieces with rated closure more often than ablations (no tonic or note-length measure), per review-round5-C02 W1 (contradicts)
- [X] T032 Rewrite the C02-R3 argument_note clause (c) sentence with closure 3.00-3.28 of 4 vs 1.29 and 'it measured no tonic or note lengths', per review-round5-C02 W2 (contradicts)
- [X] T033 Reword the Naruse link entailment to listener-judged boundaries and closure (no objective marking measure), per review-round5-C02 W4 (partial)
- [X] T034 Update redteam_response R3-F3 and must_answer to note clause (c) now matches Naruse; record a round-5 review_response, wording_log entries and search-log note "RP-044 round-5 fix"; update quickstart Results (missing)

Note (round 5): results recorded in research.md (the round-5 brief limits writes to tasks.md, research.md and trace.md, so quickstart.md was left unchanged).
