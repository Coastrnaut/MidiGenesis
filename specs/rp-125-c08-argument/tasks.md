# Tasks: Argument node C08 (RP-125)

**Input**: Design documents from `specs/rp-125-c08-argument/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/node.md, quickstart.md; RP-066..RP-069 implemented
**Tests**: none requested; validation by quickstart.md.

## Phase 1: Setup

- [X] T001 Confirm RP-066..RP-069 polish tasks (RP-066 T009, RP-067 T009, RP-068 T009, RP-069 T011) are done and `docs/lab/paper/evidence/literature/C08.json` parses
- [X] T002 Create directory `docs/lab/paper/argument-nodes/` if absent

## Phase 2: Foundational

- [X] T003 Collect inputs into scratchpad notes `sk-c08/node-inputs.md`: final links and argument notes of C08-R1..R4 (marking revision 3 ones unreviewed), the revised claim in `docs/lab/paper/evidence/literature/C08.json`, the C08 entry of `docs/lab/paper/counterarguments.md`, sections X1 and X5 of `docs/lab/paper/experiments.md`, and pillar P4, dependency bullets and the C01, C05, C13 rows of `docs/lab/paper/argument-map.md`

## Phase 3: User Story 1 - Six-field node (P1)

**Goal**: complete node file. **Independent test**: quickstart steps 1-3.

- [X] T004 [US1] Write `docs/lab/paper/argument-nodes/C08.md` heading `## C08` with **Final wording** (one sentence: standard formats support cross-tool inspection and measured roundtrip comparison on the shared subset; no lossless or deterministic roundtrip claimed as a format property)
- [X] T005 [US1] Add **Warrant** (R1 + R3 make outputs readable by other tools; R2 makes event-level comparison well defined; R4 makes losses countable after canonicalisation; cite only C08 links) and **Qualifiers** (meta-events unreliable; metrical level conventional; MusicXML faithfulness depends on exporter; loss counts agree poorly with human severity; no generator-roundtrip study in the literature)
- [X] T006 [US1] Add **Counterargument** (`counterarguments.md` C08: roundtrip is a property of the exporter/importer pair, plus "Encoding Matters" if merged) with **Response** labelled concession (tool-pair dependence) and rebuttal (scope: the paper names its pair and measures losses in X5)
- [X] T007 [US1] Add **Experiments**: X5 (21/44 identical; MGL 19/20; `generate` 2/24; 2,521 lost same-pitch overlaps dropped by the decompiler, none added; MIDI re-import and tempo/metre comparisons not run; MGL compile/decompile, not a format roundtrip) and X1 (72/72 and 60/60 byte-identical; one machine, fixed build and seed), each with direction for | against | limit

## Phase 4: User Story 2 - Edges (P2)

- [X] T008 [US2] Add **Edges** in `docs/lab/paper/argument-nodes/C08.md`: C07, C09, C20 (pillar P4), C01 (depends-on: compiled output is what is exported), C05 (supports, if the C05 row confirms tools read exported symbolic data), C13 (qualified-by: loss counts are diagnostics); each with relation and a short justification; note any correction to argument-map.md's provisional dependencies — C05 edge omitted: the C05 node rests on text and code tools only, not reading exported symbolic data; no correction to argument-map.md needed (P4 grouping confirmed)

## Phase 5: Polish

- [X] T009 Run quickstart.md steps 1-4 (word count <= 275, six fields, citations traceable, X figures match, no edits to argument-map.md, counterarguments.md, manuscript.md)
- [X] T010 Record outcome for the Phase B report; node status "drafted", awaiting the lead's adversarial check

## Dependencies

RP-066..RP-069 → T001-T003 → T004-T007 → T008 → T009-T010.

## Implementation strategy

Single pass after the evidence features; MVP = US1 (six fields), US2 adds the edges.

## Phase 6: Convergence

- [X] T011 Lead: run the adversarial check on `docs/lab/paper/argument-nodes/C08.md` after the RP-066..RP-069 re-reviews; drop or keep the "(unreviewed)" Nápoles et al. 2018 qualifier per the re-review verdict and confirm the omitted C05 edge per spec Assumptions (partial) — done: lit/review-round3-C08.json and review-round4/5-C08.json node_review (C05 non-edge confirmed; no '(unreviewed)' marker left in argument-nodes/C08.md), applied in 6007d81a; ledger RP-125 done c984103d

## Phase 7: Convergence

- [X] T012 Rewrite `docs/lab/paper/argument-nodes/C08.md` per review node_review and lead message: reviewer's counterargument response (concession: losses on every tested path; X5 MGL-only; MIDI/MusicXML pair untested); qualifier with reviewed Napoles et al., "encoder and software", "none was found"; R4 warrant adds Encoding Matters; R3 warrant notes playback (MusPy, qualitative) if words allow; restated C05 omission; align Final wording with the new revised_claim; <= 275 words per FR-003/FR-004/FR-006 (contradicts)

## Phase 8: Convergence

- [X] T013 Apply the RP-145 claim_verdict in `docs/lab/paper/evidence/literature/C08.json`: concede in `revised_claim` that "deterministic roundtrip" (claim_text) is unsupported for MIDI and MusicXML, that the only roundtrip measured is MGL-only X5 (21/44 identical) and that no MIDI or MusicXML re-import was run; name reader/converter and diff-tool/metric dependence; add a `wording_log` entry and a claim-level `redteam_response` per RP-145 claim_verdict / proposed_claim_wording (contradicts)
- [X] T014 Answer the RP-145 `strongest_counterargument` in the claim-level `redteam_response` (concede: tools, not formats, decide what is read; counts vary with tool and metric; no own MIDI/MusicXML roundtrip) and keep `counterargument` consistent per RP-145 strongest_counterargument (missing)
- [X] T015 Rewrite `docs/lab/paper/argument-nodes/C08.md` (six fields, <=275 words, target 250) to follow only from counted links after the reconcile: warrant with relabelled directness, qualifiers with the new contrary evidence, counterargument field stating RP-145's strongest counterargument and the honest answer, experiments X5/X1 with "MIDI re-import not run", new merges marked "(pending re-review)" per FR-003/FR-004/FR-006 and RP-125 acceptance (contradicts)

## Phase 9: Convergence

- [X] T016 Reword `revised_claim` from "let named tools read the same material" to "use formats that named tools read" (untested for MidiGenesis exports) per review-round4-C08.json claim_wording (1) (contradicts)
- [X] T017 Correct the claim `counterargument`: TSM diff 2.1-4.4x on five of six pairs; "OMR-NED and SER differ up to 2.3x in magnitude and 1 vs 43 points in the size of an encoding gap" per review-round4 claim_wording (2) (contradicts)
- [X] T018 Move `claim_redteam_response` into a claim-level `redteam_response` with ids CL-01..CL-03 and `answer_type`; note in CL-02 that the red team's ">2x by metric" was itself overstated and is not conceded on the facts; add a `wording_log` entry per reconcile brief answer-code legend / review-round4 redteam_coverage (partial)
- [X] T019 Rewrite `docs/lab/paper/argument-nodes/C08.md` per review-round4 node_review: "use formats that named tools read"; R2 warrant "3-5% missing or extra notes but 13.63% duration errors"; R3 "same study, fewer duration and staff errors"; qualifiers "2-4x on five of six pairs between diff tools and up to 2.3x between metrics", one severity term ("only moderately"); remove "pending re-review"; at most 275 words (contradicts)

## Phase 10: Code alignment (paper-code-mismatches item(s) 10, 2026-12-03)

**Goal**: paper text for C08 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T020 Verify the code facts of paper-code-mismatches item(s) 10 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: src/export/package.cpp:223, :229, :244, :249-250 (unlisted MusicXML drops), src/midi/smf.cpp:231-245 (overlap rewrite), src/mcp/export_tools.cpp:116 (structure check MCP-only)
- [X] T021 Correct `docs/lab/paper/evidence/literature/C08.json` to match the code, neutrally and without product promises: `revised_claim` (known drops sentence), `gaps`; add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T022 Correct `docs/lab/paper/argument-nodes/C08.md`: Qualifiers: silent MusicXML drops (<= 276 words whole file, the pre-existing count); shorten fields, never drop them
- [X] T023 Correct the shared paper text that states the same thing: manuscript.md §3.8 MusicXML sentence
- [X] T024 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C08.json` parses

## Phase 11: Convergence (review round 5)

- [X] T025 Correct the claim-level `counterargument` ("six of seven pairs"; "in the quartet texture, 1 vs 43 points") and redteam_response CL-02 (same two facts) per review-round5-C08.json claim_wording / redteam_coverage (contradicts)
- [X] T026 Verify at origin/main (ef73eb90) and apply the code-alignment precision fixes: `revised_claim` "tempo changes after the first tick" (src/export/package.cpp:249-250 uses bpmAt(0) only) and `gaps` "src/midi/smf.cpp:231-251, applied at :317"; report the manuscript Sec 3.8 replacement to the lead instead of editing manuscript.md per review-round5-C08.json code_alignment_review (contradicts)
- [X] T027 Correct `docs/lab/paper/argument-nodes/C08.md` Qualifiers: "six of seven pairs between diff tools"; "doubled pitches, unequal chord durations" (chord durations are unified, not dropped; package.cpp:223); keep the whole file at most 275 words per review-round5-C08.json node_review (contradicts)
- [X] T028 Add claim-level `review_response` items with `answer_type` for every round-5 finding and `wording_log` entries with the previous wording; run `python -I scripts/quality_gate.py scan` and check C08.json parses per FR-007 / FR-008 (partial)

## Phase 12: Warrant joining clause (RP-002 FR-002, checklist review 2026-12-03)

- [X] T029 Add the FR-002 joining clause to the Warrant of docs/lab/paper/argument-nodes/C08.md (RP-002 T046): "Jointly: R1 gives readers, R2-R3 what each format carries, R4 enumerable differences." (revised_claim sentence 1; C08-R1..R4 revised_text). Trim: Response "conceded (Claim narrowed); for MidiGenesis exports, a proposal, not a result." (the dropped sentence restated the Claim's named-tool-and-metric scope; concession kept). Six fields 274 -> 274 (RP-002 rule: six field lines, bold labels included; heading, bullet markers, Check excluded); Edges unchanged
- [X] T030 Update the node heading in spec.md, contracts/node.md and data-model.md from `## C08` to `### C08 (RP-125) - <title>` and the word-count note from whole-file `wc -w` to the RP-002 rule, with dated notes (RP-002 T049)

## Phase 13: Joining-clause review (independent reviewer, 2026-12-03)

- [X] T031 Review the T029 joining clause and trim against lit/C08.json, FR-002 and review-round3..5-C08 — done: clause was telegraphic; now "Jointly, R1-R3 show what named tools read in each format, and R4 makes roundtrip differences enumerable." (claim: formats named tools read; differences enumerable for a named tool; no lossless claim); Response trim keeps review-round4-C08's concession and "proposal, not a result"; to make room, R4 "Canonical forms give diff tools fixed units" (listing moved to the clause). Six fields 274 by the RP-002 rule

## Phase 14: Convergence

- [X] T032 Update quickstart.md step 1 and contracts/node.md item 2: step 1 counts the whole file with `split()` (290 today, over 275, while the node is 274 by the RP-002 rule that the T030 note adopted) and checks labels `Final wording` and `Counterargument`, which the node no longer uses (`Claim (final)`, `Strongest counterargument`), so it prints False for two fields; replace with the RP-002 six-field count over the six current labels, with a dated note, per SC-001 (contradicts) — done: quickstart step 1 now runs the RP-002 six-field count over the current labels (prints '6 274'), dated note on the old whole-file split() (290) and old labels; contracts/node.md item 2 states the RP-002 rule with a dated note

## Phase 15: Convergence

- [x] T033 Add the Check line to the C08 node (it has none) in the recorded form "- **Check:** review-round5-C08 — revise, applied; closed (adversarial-review.md, Round 2 (node checks))" (lead decision 2026-12-03), outside the word count, per rp-002 FR-007 and the umbrella contract (missing) — open: C08 node edits belong to the agent holding C03-C08 (lead) — done: Check line added to C08 (2026-12-03), word count unchanged (274)
