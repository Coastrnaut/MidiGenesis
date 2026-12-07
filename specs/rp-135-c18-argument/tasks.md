# Tasks: Argument node C18 (RP-135)

**Input**: specs/rp-135-c18-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/node-c18.md, quickstart.md)
**Prerequisites**: RP-106..RP-109 implemented (Phase B order); lead's "proceed".
Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: %USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c18/node/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c18/node/ (argument-nodes/ already exists with C01-C07)

## Phase 2: Foundational
- [X] T002 Read the final lit/C18.json (revised_claim, R1-R4 revised_text and argument_note, counterargument, gaps) and list the C18 rows with counted=True in claim-evidence-matrix.csv into sk-c18/node/sources.txt
- [X] T003 [P] Read counterarguments.md § C18, experiments.md (§1 blocked arms incl. RQ18; X6 table row melody.motif_recurrence) and preregistration.json (RQ18 "no album layer in product") and note what bears on C18 in sk-c18/node/sources.txt
- [X] T004 [P] Read the revised claims in lit/C01.json, lit/C13.json, lit/C14.json, lit/C15.json and lit/C19.json and the P1 → P2 dependency in argument-map.md to confirm or drop each proposed edge (research.md D4)

## Phase 3: User Story 1 - Complete node for C18 (P1)
Goal: six-field block per contracts/node-c18.md, about 250 words or fewer, every statement traced.
Independent test: quickstart.md steps 1-3.
- [X] T005 [US1] Write "Claim (final)" in argument-nodes/C18.md: 1-2 sentences distilled from revised_claim ("encode and check" measurable cross-track constraints; perceived coherence not claimed; arcs user-set) (research.md D1)
- [X] T006 [US1] Write "Warrant" in "C18, because R1 ...; R2 ...; R3 ...; R4 ... Together ..." form from the final reason texts, naming only counted links
- [X] T007 [US1] Write "Qualifiers": palette evidence audio-only and partly production imprint; order evidence from audio features and playlists with disagreeing arcs; duplication evidence corpus-to-output; the product has no album layer; revision-3 merges await re-review
- [X] T008 [US1] Write "Strongest counterargument" = production/performer identity plus small order effects (Kim et al.; Neto et al. 2025 random-control result) with the concession and narrowing (research.md D2); a pending link (e.g. Vall et al.) may be named once as "pending re-review"
- [X] T009 [US1] Write "Experiments": no X1-X7 run includes an album-level plan; RQ18 blocked (no album layer); X6 found melody.motif_recurrence invariant to tempo, velocity and transposition and lower after a pitch shuffle in 24/24 pieces, within single pieces only (research.md D3); no provider observations
- [X] T010 [US1] Write the "Check: pending (lead), see adversarial-review.md round 2" line

## Phase 4: User Story 2 - Edges fit the combined thesis (P1)
Independent test: quickstart.md step 4.
- [X] T011 [US2] Write "Edges" in argument-nodes/C18.md from T004: depends on C01, depends on C15, depends on C19, qualified by C13, and C14 only if its revised claim supports a consistency-vs-diversity trade-off; each with a one-clause justification; record dropped edges and why in specs/rp-135-c18-argument/trace.md

## Phase 5: Polish
- [X] T012 Build the trace table (sentence → matrix row | counterarguments.md entry | X result | claim text) in specs/rp-135-c18-argument/trace.md; remove or reword any untraced sentence in argument-nodes/C18.md
- [X] T013 Run quickstart.md steps 1-6 (six fields, <= ~250 words with heading and Check line excluded, traces, no perceived-coherence claim, edges, write scope) and fix failures in argument-nodes/C18.md only
- [X] T014 Report to the lead: node path, word count, edges kept or dropped, and that argument-map.md, adversarial-review.md, lit/C18.json, the ledger and the manuscript were not edited

## Dependencies
T001 → T002, T003, T004 (parallel) → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014.

## Parallel example
T003 (register and experiments) and T004 (other claims' texts) read different files and can run together.

## Implementation strategy
MVP = the six-field node (US1 + US2 together, as the node is one block); then trace audit.

## Phase 6: Convergence
- [X] T015 Bring argument-nodes/C18.md to <= 275 words including the heading (target ~250) per FR-007/SC-003 and review node_review word_count (partial)
- [X] T016 Fix the warrant: R3 cites Neto 2024/2025 for position regularities only and Bittner/Schweiger for checkable transition objectives (not Neto 2025 for transitions); name Flexer and Schnitzer 2009 vs Flexer 2007; add Savage (R2) and Choi/Sturm (R4) as counted per FR-002/FR-003 and review node_review issues 1-2 (contradicts)
- [X] T017 Qualifiers: say the album plan is an unimplemented design (no album layer, preregistration RQ18), replace "corpus-to-output" with "corpus-to-output and within one dataset, never among generated album tracks", note R3 has 0 direct and no study tests motif reuse across album tracks per FR-003 and review node_review issues 4-5 (partial)
- [X] T018 Counterargument: remove the stale "pending re-review: Vall et al." (now reviewed: valid but weak), add the second strongest counterargument (album plan unimplemented, so joint satisfiability with diversity is untested) per FR-006 and review node_review issues 3 and 7 (partial)
- [X] T019 Experiments: "RQ18 blocked, RQ19 deferred" per preregistration.json and FR-005 (contradicts)
- [X] T020 Claim: use "similarity-based duplication thresholds" and say diversity was dropped and why per review claim_wording (partial)
- [X] T021 Edges consistent with the other nodes (read, not edited): depends on C01 (proposed; reciprocated by C01), supported by C03 and C17 (both list "supports C18"), related to C15 (proposed; C15 has no C18 edge) and C19 (proposed; C19 says related), sibling of C16, qualified by C13 (proposed, not reciprocated); drop "depends on C15/C19"; update trace.md per SC-004 and review node_review issue 6 (contradicts)

## Phase 7: Convergence
- [X] T022 Add the claim-level `redteam_response` to lit/C18.json (lead brief for red team RP-155; it overrides FR-008 for this field only): CL-01 claim_verdict narrow (b), CL-02 strongest_counterargument (c), CL-03 proposed_claim_wording adopted with adaptations (b: RQ19 deferred, not blocked; the album plan is a design with no album layer in MidiGenesis), CL-04 the red team's disclosed blindness lapse (PDF cache listed and C18 sources read in Phase 1, flagged as citation-chased and excluded from base rates), CL-05 source deviation, base rates and unread paywalled leads per FR-006 (missing)
- [X] T023 Replace `revised_claim` with the red team's proposed wording, adapted (keep the old text in `revised_claim_before_redteam`); set `counterargument` to the red team's strongest counterargument (keep the old text in `counterargument_before_redteam`); add a wording_log entry citing redteam-RP-155 per FR-006 (partial)
- [X] T024 Rewrite argument-nodes/C18.md to at most 275 words including the heading: narrowed claim; R1 states only the audio property and is conceded (0 direct for a MIDI plan); R1 and R3 0 direct; counterargument field = the red team's strongest counterargument plus the honest answer (conceded: a design description, no album plan run); new merges marked "(pending re-review)"; drop "Red team RP-155 (pending)"; keep the edges, RQ18 blocked and RQ19 deferred per FR-001/FR-003/FR-006/FR-007 (partial)
- [X] T025 Append a "Red team RP-155 revision" section to specs/rp-135-c18-argument/trace.md that maps each new node sentence to its source per SC-002 (partial)
- [X] T026 Run the counting-field check (every link has non-empty source_url, access == "full_text" and a sha256) and confirm that C18.json parses; list the exceptions for the lead per the brief's "Never break counting" rule (partial)

## Phase 8: Convergence
- [X] T027 Rewrite argument-nodes/C18.md (<= 275 words including the heading) per review-round4-C18 node_review: R1 warrant states the rewritten measurable R1 (within-album spectral similarity above the artist baseline, checkable) and Qualifiers say 'R1 motivates, does not support, a palette constraint' (no symbolic counterpart found); R2 warrant '(Janssen; Savage; weaker: Meredith; Krause on opera audio)'; R3 warrant cites Neto 2024/2025 and Schweiger for regularities against shuffles and Bittner only for a checkable transition objective; Qualifiers add that transformed copies largely evaded expert screening (Sturm) and scope Daikoku to a cross-cultural sample of traditional songs without 'pending re-review'; per FR-002/FR-007 (contradicts)
- [X] T028 Edges: drop the unreciprocated 'related to C15' and 'qualified by C13' edges (C15.md and C13.md carry no C18 edge; other claims' nodes are not edited), keep C01 (proposed), C03, C17, C16 sibling, C19 (proposed), per review-round4-C18 node_review edges (partial)
- [X] T029 Update the claim-level redteam_response in lit/C18.json: CL-01 records that R1 is now 'narrowed' (rewritten to its measurable property after the round-4 why-test), and add a CL item for review-round4-C18 (Ren range and Zamani bearing corrected, Sturm reading reversed); check revised_claim still follows (screens 'catch near-verbatim copies' while transformed copies evade), wording_log entry, per FR-008 and review-round4-C18 claims (partial)
- [X] T030 Append a 'Round 4 revision' section to specs/rp-135-c18-argument/trace.md mapping each changed node sentence to its source, and run the counting-field check (every link: non-empty source_url, access == full_text, sha256), listing exceptions for the lead, per SC-002 and the brief's never-break-counting rule (partial)

## Phase 9: Convergence
- [X] T031 Revise argument-nodes/C18.md per review-round5-C18 node_review and wording_proposals (<= 275 words): drop Flexer 2007 from the R1 warrant; R1 qualifier 'R1 shows checkability against a baseline, not a palette effect: audio, largely production; no symbolic counterpart found (0 direct).'; Sturm qualifier 'Transformed copies were caught only inconsistently, even by experts (Sturm).'; name SSIMuse in the R4 warrant if words allow, per FR-002/FR-007 (contradicts)
- [X] T032 Replace in lit/C18.json revised_claim 'while transformed copies largely evade even expert screening' with 'while transformed copies are caught only inconsistently, even by expert screening', and correct CL-06 to the inconsistent-detection reading (with the Sec 4.1 vs Table 2 conflict) and the R1 count 4/3; wording_log, per FR-008 and review-round5-C18 wording_proposals (contradicts)
- [X] T033 Append a 'Round 5 revision' section to trace.md and rerun the counting-field check and the in-memory count (expected R1 4/3, R2 4/2, R3 4/0, R4 5/4), per SC-002 and the brief (partial)

## Phase 10: Code alignment (paper-code-mismatches item(s) 1, 17, 2026-12-03)

**Goal**: paper text for C18 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T034 Verify the code facts of paper-code-mismatches item(s) 1, 17 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: src/composer/album.cpp:254, :266-284; src/composer/album_metrics.cpp; src/cli_ws/ws_cli.cpp:994-1001; tests/fixtures/album/; MG-629/630 pending in the engineering ledger
- [X] T035 Correct `docs/lab/paper/evidence/literature/C18.json` to match the code, neutrally and without product promises: `revised_claim` (album layer exists, merged not gated; RQ18 runnable offline), `counterargument`, `gaps`; add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T036 Correct `docs/lab/paper/argument-nodes/C18.md`: Claim, Qualifiers, Response, Experiments (six fields <= 275); shorten fields, never drop them
- [X] T037 Correct the shared paper text that states the same thing: manuscript.md §3.9, Table 2, Table 7 RQ18 row; experiments.md blocked arms; handoff.md RQ18; novelty-matrix.md album row
- [X] T038 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C18.json` parses

## Phase 11: Convergence

- [X] T039 Add a row to `trace.md` for the code-alignment C18 node change: Qualifiers sentence (album layer merged, not gated; motif recurrence and one fixed arc only), the Response wording and the Experiments RQ18 status, sourced to lit/C18.json revised_claim, counterargument and gaps (src/composer/album.cpp:254, :266-284; src/cli_ws/ws_cli.cpp:994-1001), so every node sentence stays traced per quickstart trace audit (partial)

## Phase 12: Round 6 review (review-round6-C18, 2026-12-03)

**Goal**: apply review-round6-C18 fixes 1-7 (wording and code status only; counts unchanged). **Independent test**: node <= 275 words by `wc -w` (heading included); every changed C18.json text field has a wording_log entry with its previous wording; each code fact has a file:line on origin/main ef73eb90.

- [X] T040 Replace argument-nodes/C18.md with review-round6-C18 node_review.proposed_node_275_words (Qualifiers drop the album-layer sentence; Response names what the unevaluated album layer checks; Experiments 'RQ18 offline arms runnable, not run'); confirm 275 words by wc -w, per review-round6-C18 issue 1 and FR-007 (contradicts)
- [X] T041 Replace lit/C18.json revised_claim sentence 2 and last clause with the review's wording (gated on main, MG-629/630 pass; tempo band, key set and neighbour distinctness checked; no similarity-based duplication screen in the album layer; 'Since the build pinned ... has gained'; offline arms only, LLM-planned arm needs a provider cap); keep the old text in revised_claim_before_round6; wording_log, per issues 2-6 (contradicts)
- [X] T042 Correct lit/C18.json gaps code-alignment sentence (gating status with batch gate 20261203T181655Z; duplication-screen scope with album.cpp:167, 664 and diversity.h:70-88; tempo band and key set checked, album.cpp:666-690; RQ18 offline arms only); wording_log, per issues 2-5 (contradicts)
- [X] T043 Append dated round-6 addenda to CL-02 (album layer merged after the pin; conclusion unchanged; '(awaiting re-review)' -> '(reviewed, rounds 4-6)') and CL-03 (adaptation (1) superseded by the code alignment); add CL-07 answering review-round6-C18 (answer_type b), per issue 7 (partial)
- [X] T044 Append a 'Round 6 revision' section to trace.md for the changed node sentences, run the counting-field check and the in-memory count (expected R1 4/3, R2 4/2, R3 4/0, R4 5/4) and `python -I scripts/quality_gate.py scan`, per SC-002 and the brief (partial)

## Phase 13: Joining clause in the Warrant (RP-002 FR-002, 2026-12-03)

**Goal**: the Warrant says how the four reasons together reach the claim (RP-002 FR-002, "Checklist review 2026-12-03" clarification), with no new fact and no claim stronger than Claim (final). **Independent test**: the Warrant ends with one joining clause naming R1-R4; the six fields are <= 275 words by the RP-002 counting rule (whitespace tokens of the six bulleted fields with bold labels; heading, Open items and Check excluded).

- [X] T045 Node Warrant: add "Jointly, R1-R3 give measurable counterparts for palette, motifs and order, and R4 a near-duplicate bound, so each could be checked." from C18-R1..R4 revised_text and revised_claim ("could", "only counterparts"); no trims; trace.md section; six fields 254 -> 274 words — done
- [X] T046 Run `python -I scripts/quality_gate.py scan` (T10 clean) and the RP-002 word count — done

## Phase 14: Convergence

- [X] T047 Replace FR-007/SC-003's whole-block `wc -w` count by the RP-002 counting rule (six field lines with bold labels; heading, bullet markers and Check excluded; the node is 274 by that rule, 294 by whole-file `wc -w`), with a dated note, per FR-007 and SC-003 (contradicts) — done: FR-007, SC-003 and the word-count Clarification amended with dated notes (RP-002 rule, hard limit 275); plan.md Testing, data-model.md Validation and checklist CHK012 aligned; node 274 by the RP-002 rule

## Phase 15: Node Check line and edge status (RP-002 T057, T042; 2026-12-03)

- [X] T048 Node Check line (outside the word count): "Check: pending (lead)." -> "Check: review-round6-C18 — revise, fixes applied; closed (adversarial-review.md, Round 2 (node checks)).", from docs/lab/paper/adversarial-review.md "Round 2 (node checks)" — done
- [X] T049 Node Edges: "related to C19 (proposed)" -> "relates to C19" (C19 Edges state "related to ... C18"; label form of C02, C16); six fields 274 -> 273 words — done

## Phase 16: Convergence

- [X] T050 Add a trace.md edge row for the node Edges now reading "relates to C19" (trace rows 62 and 143 still say "related to (proposed)" and quote C19 as "related to C18 (proposed: ...)"; C19 Edges now read "related to C13, C18 and C20 (C18, C20 reciprocated)"), and align plan.md Summary ("275-word hard limit by `wc -w` including heading and Check line") with the RP-002 rule of FR-007/SC-003 with a dated note, per SC-002, SC-004 and FR-007 (partial) — done: trace.md gained an edge-row refresh table (C19 relates to, reciprocated, quoting C18 and C19 Edges; C16 row noting C16 now 'relates to C18 (tempo)' and the C18 'sibling' label open for the C18 owner); plan.md Summary word rule aligned to the RP-002 rule with a dated note

## Phase 17: Convergence

- [X] T051 Update FR-001, data-model (Edges row "depends on C01 (proposed) ... related to C19 (proposed)", Check row "pending (lead).") and the contract Check line to the node's current edges (depends on C01; relates to C19, reciprocated) and recorded Check form, with dated notes, per FR-001, SC-002 and contracts/node-c18.md (contradicts) — done: FR-001, data-model Edges and Check rows and the contract block updated with dated notes
- [x] T052 Relabel the C18 node edge "C16 sibling" to an RP-002 label ("relates to C16 (tempo)", matching C16's "relates to C18 (tempo)"), word-neutral, per spec edge clarification and rp-002 FR-007 (contradicts) — open: C18 node edits are outside this pass's scope (lead) — done: C18 Edges now read "relates to C19, C16 (tempo)" (2026-12-03), word count unchanged (273); argument-map.md C16 - C18 row relabelled to the relates-to form

## Phase 18: Convergence

- [X] T053 Replace quickstart step 1 (a `\w+` count of the whole file, heading and Check included) with the RP-002 six-field one-liner FR-007 names, with a dated note, per FR-007 and SC-003 (contradicts) — done: quickstart step 1 runs the RP-002 one-liner (prints '6 273') with a dated note
- [X] T054 Update the data-model Edges row ("C16 sibling ... relabel open for the C18 owner") to the node's current edge "relates to C16 (tempo)" (T052), with a dated note, per SC-004 (partial) — done
- [X] T055 Append a trace.md edge row for the C16 relabel superseding "sibling (node wording, unchanged)", per SC-002/SC-004 (partial) — done: trace.md section "Edge relabel C16 (T052, convergence T055, 2026-12-03)"
