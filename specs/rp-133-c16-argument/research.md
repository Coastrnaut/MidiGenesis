# Research: Argument node C16 (RP-133)

## R1. Final wording
- Decision: start from the revised claim in `lit/C16.json`; shorten to the node limit without strengthening it: meter-
  aware rhythm representations and velocity/timing parameters make timing, density and dynamics controllable and
  measurable in learned generators; conditioning parts on shared context gives measurable cross-part relations
  (rhythmic alignment shown only in audio); targets are style-relative ranges, not maxima.
- Rationale: FR-009; the claim's "improve control" is supported as controllability and measurability, not quality.

## R2. Warrant
- Decision: "C16, because explicit grid tokens constrain timing (R1), conditioning yields measurable cross-part
  relations (R2, narrowed), velocity/timing are the parameters models encode and evaluate (R3), and genre-relative
  ranges avoid universal thresholds (R4)". R1+R3 carry controllability and measurement; R2 extends it across parts
  with the audio limit; R4 sets how targets are chosen.

## R3. Counterargument
- Decision: register entry (deterministic renderer → trivial adherence; grid over-regularisation; MuseGAN overshoot).
  Concede: adherence is not rhythm quality; X1 shows a deterministic realisation, so MidiGenesis adherence is partly by
  construction. Rebut (scoped): the literature measures these attributes on learned generators where adherence is not
  trivial (FIGARO ablation drop; Pop Music Transformer beat STD), so measurability holds; over-regularisation is
  answered by R4 style-relative ranges.
- Alternatives: the pending listening counterevidence (Senn, Datseris) as strongest (rejected while uncounted; named in
  Open items and folded in if re-review counts it first).

## R4. Experiments
- Decision: X3 bears: `density` monotone (ρ 0.88-0.89 sampled; post hoc ρ 0.97-0.98 over integer levels 1-4; truncation
  deviation noted); `energy` weak and thresholded, no velocity control (ρ ≥ 0.8 in 0 of 6) — a limit on expressive
  parameters. X1 bears on the counterargument only. Not bearing: X2 (C01/C02 adherence), X4 (C07), X5 (C08), X6 (C13;
  its accent-alignment note is metric validity), X7 (C14).

## R5. Edges
- Decision: C16 depends on C01 (the plan carries the parameters; confirm against C01's node); C16 supports C03 only if
  C03's revised text relies on exposed parameters being followed (it does: "expose parameters that listeners or
  measures confirm are followed"); C13 qualifies C16 (measures are diagnostics, not quality); C15 and C18 siblings, no
  edge unless their text states a dependence; C19 no edge. (Updated 2026-12-03, T052: the node now "relates to C17
  (energy), C18 (tempo)", the non-inferential label of the RP-002 edge clarification; the C15 sibling note is dropped.)

## R6. Word count
- Decision: count words in the six field bodies, headings excluded; target 250, hard limit 275.

## Trace table (filled in Phase B)

| Node statement | Source (matrix row / register / X result) | Counted? |
|---|---|---|
| Meter-aware representations make timing controllable/measurable (learned) | C16-R1 matrix rows: Huang2020pop, Makris2019conditional, Rtte2023figaro | yes (3) |
| Velocity/timing parameters encoded and evaluated | C16-R3 rows: Gillick2019learning, CancinoChacn2018computational, Oore2020this | yes (3) |
| Conditioning gives measurable cross-part relations; rhythmic alignment only audio | C16-R2 rows: Ren2020popmag (chord agreement, symbolic), Wu2022jukedrummer (beat F1, audio) | yes (2) |
| Targets style-relative; reference distributions | C16-R4 rows: Gouyon2004dance, Dixon2004towards (one corpus), Yang2020on | yes (3) |
| No rule-based role-rhythm study; one reference drum track | lit/C16.json revised_claim; register C16 reviewer line and JukeDrummer Sec 7 contrary | register |
| Counterargument (trivial adherence, over-regularisation, MuseGAN overshoot) | counterarguments.md C16 entry and C16-R1/R2 contrary lines (Pop Music Transformer, Theme Transformer, MuseGAN) | register |
| MidiGenesis adherence partly by construction | experiments.md X1 (72/72, 60/60 byte-identical) | X result |
| FIGARO ablation 0.996 to 0.795 | C16-R1 matrix row Rtte2023figaro (Table 3c) | yes |
| density ρ 0.88-0.89; post hoc 0.97-0.98 | experiments.md X3 density | X result |
| energy weak, thresholded, velocity ρ ≥ 0.8 in 0 of 6 | experiments.md X3 energy | X result |
| X2/X4-X7 not bearing (claims tested) | experiments.md section headings; C01 node | X result |
| Edge C01 (plan carries parameters) | argument-map.md P1 → P2 line; argument-nodes/C01.md edges | map/node |
| Edge C03 (measurability) | lit/C03.json revised_claim ("measures confirm are followed") | claim text |
| Edge C13 (diagnostics) | lit/C13.json revised_claim | claim text |
| Open items: pending merges | RP-098..RP-101 merges in lit/C16.json (revision 3) | no (Open items only) |

## Round-3 trace table (review-round3-C16.json applied; supersedes the rows above where they differ)

Word count after round 3: 263 in the six field bodies (272 with the heading line), limit 275.
Counted total corrected to 17 (R1 4, R2 3, R3 4, R4 6); T017's "19" was an arithmetic slip.

| Node statement | Source (C16.json / review / X result) | Counted? |
|---|---|---|
| Timing and density controllable; timing, density, dynamics measurable | C16-R1 links Huang, Makris 2019, FIGARO, BEAT; C16-R3 links | yes (R1 4) |
| Dynamics control only jointly | FIGARO Table 3c (velocity MOA .646 to .205 with meta tokens removed together); review node issue 1 | yes (FIGARO) |
| Symbolic cross-part: chord agreement; one listener rating of rhythmic fit, no unconditioned control | C16-R2 links PopMAG (direct), Makris 2022 (direct, Grooviness only) | yes (R2 3) |
| Onset alignment only in audio | C16-R2 link JukeDrummer (direct by C16 rule; audio) | yes |
| Velocity and micro-timing encode performance variation | C16-R3 links Gillick, Cancino-Chacón, Oore (direct after relabel), Nelias | yes (R3 4) |
| Style- and tempo-relative soft ranges | C16-R4 revised_text (lead decision 2); links ballroom pair, Yang and Lerch, Srinivasamurthy, London et al., Nelias | yes (R4 6) |
| R4 adds Hindustani and Malian corpora (indirect) | C16-R4 links Srinivasamurthy 2017, London, Polak and Jacoby 2016 | yes |
| Microtiming concession (Senn; Datseris) | C16-R3 contrary entries Senn 2016, Datseris 2019 (accurate per review) | contrary |
| One systematic jazz pattern raised swing (Nelias, Datseris's group) | C16-R3 link Nelias 2022 (OR 7.48); same-group note in Datseris entry | yes |
| BEAT partly answers over-regularisation (fidelity only) | C16-R1 link BEAT entailment (curator's reading of the groove-consistency column) | yes (as fidelity) |
| density rank-ordered over 3 distinct sampled levels | experiments.md X3 (0.4 and 0.6 identical output) | X result |
| Edge: depends on C03 | argument-nodes/C03.md ("supports C15, C16, C18") | node (reciprocated) |
| Edge: depends on C01 | argument-nodes/C01.md ("supports ... C16 (timing parameters)"; refreshed 2026-12-03, T052) | node (reciprocated) |
| Edge: qualified by C13 | argument-nodes/C13.md ("qualifies C02-C06, C08, C15-C17"; refreshed 2026-12-03, T052) | node (reciprocated) |
| Edge: relates to C17 (energy) | argument-nodes/C17.md ("relates to C16 (energy parameter, X3)") | non-inferential (reciprocated) |
| Edge: relates to C18 (tempo) | argument-nodes/C18.md Response ("album layer checks motif recurrence, one arc, tempo and keys"); C18 Edges still read "C16 sibling" (T052, 2026-12-03: relabel flagged for RP-135); C15 sibling dropped (pillar table) | non-inferential (C18 label pending) |
| X2, X4-X7 test C01, C07, C08, C13, C14 | experiments.md RQ labels (X2 RQ01/RQ17, X4 RQ07, X5 RQ08, X6 RQ13, X7 RQ14); C01 node "X3-X7 (test C03/C16, C07, C08, C13, C14)" (T053) | X design |
| X3 density 0.4 and 0.6 truncated identically | experiments.md X3 ("levels 0.4 and 0.6 produce identical output") | X result |

## Red-team trace table (redteam-C16.json, RP-153; supersedes earlier rows where they differ)

Word count: 264 in the six field bodies (273 with the heading line), limit 275. revised_claim narrowed in
lit/C16.json (wording_log); claim-level answers in `redteam_response_claim`; per-reason answers in each reason's
`redteam_response`.

| Node statement | Source | Counted? |
|---|---|---|
| Settable and measurable; by construction in a deterministic engine | redteam strongest_counterargument; revised_claim | concession |
| Metre information changes timing regularity, not reliably toward human values | C16-R1 revised_text; links Huang (downbeat salience), Makris 2019, FIGARO (joint), BEAT; contrary Jazz Transformer, Theme Transformer | yes (R1 4) |
| Cross-part relations measurable (chord agreement; audio beat alignment; one fit rating), not coordination | C16-R2 revised_text; links PopMAG, JukeDrummer, Makris 2022; contrary MuseGAN shuffle, MMT | yes (R2 3) |
| Velocity and onset timing standard measurable parameters | C16-R3 revised_text; links Gillick, Cancino-Chacón (indirect), Oore, Nelias | yes (R3 4) |
| Timing norms differ by style and tempo; soft ranges reported as fidelity | C16-R4 revised_text; 6 links; contrary Sturm, MMT, Loughran and O'Neill | yes (R4 6) |
| Nothing supports MidiGenesis role rhythms or symbolic onset alignment | C16-R2 redteam_response (concede) | concession |
| Velocity a renderer-dependent proxy, measured as MIDI numbers | C16-R3 contrary Cancino-Chacón Sec 4.1.3 (pending); experiments.md X3 | contrary (pending) |
| Preset ranges hand-set conventions; fit is conformity | src/generators/genre_profiles.cpp ("general practice convention"), song.cpp (out-of-range allowed); C16-R4 redteam_response | repository fact |
| Bar/Position not separated from grid resolution | Pop Music Transformer Table 3 Baseline 3 (contrary); Fradet 2023 (contrary, pending) | contrary |
| Yet adherence is not automatic: energy did not move velocity | experiments.md X3 energy (rho >= 0.8 in 0 of 6) | X result |
| Microtiming conceded; one jazz pattern raised swing | C16-R3 contrary Senn, Datseris; link Nelias | yes / contrary |

## Review round 4 trace (review-round4-C16.json, 2026-12-03)

| Node statement (changed) | Source |
|---|---|
| Claim: 'velocity via MGL' | deviations.md item 2 (no strategy parameter named velocity); src/mgl/parser.cpp PATCH VELOCITY; song.cpp energy scaling |
| Warrant: R2 'cross-part relations have discriminating metrics (R2, replaced; not role rhythms)' | C16-R2 status replaced, revised_text (RP-099 T029) |
| Qualifiers: 'no study found' | search-log-C16 lines 15-16; red-team screen; review round 4 no_direct_search_review |
| Response: Bar/Position downbeat salience only; invalid positions | Pop Music Transformer Table 3 (Baseline 2 = Baseline 3); Fradet Table 2 (TSEtime not applicable to TimeShift) |
| Response: X3 density 0.4 and 0.6 identical; energy did not control mean velocity | experiments.md X3 lines 66-82; deviations.md item 13 |
| Open items: 17 counted, 10 direct; R2 3 (2), R3 4 (2), R4 6 links in 5 lines (2) | review-round4-C16 reasons; lead decision 2026-12-03 (JukeDrummer indirect; Oore indirect; Nelias direct, tempo half) |
| C16.json counterargument, gaps, claim-level redteam_response CL-01..CL-03 with answer_type | review-round4-C16 claim_wording (3), redteam_coverage |

Six field bodies: 265 words (whitespace split, labels and **Response:** excluded); limit 275.

## Review round 5 (review-round5-C16.json, 2026-12-03)

| Node or record element | Source |
|---|---|
| Claim sentence 2: 'metre information changes timing statistics, and cross-part relations are measurable (chord agreement across representations; audio beat alignment under conditioning; one symbolic fit rating)' | review-round5 wording_proposals.node_claim; PopMAG Table (representation contrast under identical chord conditioning); JukeDrummer (audio, indirect) |
| C16.json revised_claim sentence 2 (reviewer text) and wording_log entry | review-round5 wording_proposals.revised_claim_sentence_2, claim_wording |
| Qualifiers: 'renderer-dependent proxy (MIDI numbers)' (2 words trimmed to stay word-neutral) | unchanged meaning; RP-100 R3 |
| Open items: merges reviewed in round 5; counts unchanged at 17/10; BandCondiNet awaiting review; narrow R2 red team pending | review-round5 node_review issue 6, matrix_check, redteam_recommendation |
| C16.json gaps: BandCondiNet symbolic cross-track ablation on chord accuracy (0.4946 to 0.4844; 0.4024 to 0.3855), the onset gap stays open | arXiv 2407.10462 Table (screened full text; docs/pdf/arxiv-2407.10462.pdf sha256 383528ab...) |

Six field bodies: 265 words (whitespace split, labels and **Response:** excluded); unchanged from round 4; limit 275.

## Review round 6, supplementary red team redteam-RP-153-R2 and the tempo-range audit (2026-12-03)

| Node or record element | Source |
|---|---|
| Claim: by construction, cross-part alignment is rule conformance, not coordination | redteam-C16-R2 claim_level_comment; Jacoby, Polak and London 2021 (C16-R2 contrary) |
| Claim: cross-part metrics respond to setup (chord-condition adherence; audio beat alignment; one symbolic fit rating), none part-to-part, unvalidated without shuffled and real references | C16-R2 revised_text (RP-099 T045); PopMAG, BandCondiNet (Sec 3.1.1 Eq. 1), JukeDrummer, Makris 2022 Table 4; contrary MuseGAN, Salem 2025, COCOLA, APA |
| Claim: 'soft in generation; genre specialist checks tempo hard' | main 9f61236b: song.cpp:105, ai.cpp:345-347, genre_specialist.cpp:55-70 and 495-545 |
| Warrant: 'timing statistics (R1)'; 'cross-part metrics are computable and responsive (R2)' | review-round6 node_review issue 2; R1 and R2 revised_text |
| Qualifiers: '(MIDI numbers)' and Response wording trimmed to keep the limit; meaning unchanged | word budget |
| Open items: Counted 18, 11 direct; R2 4 (3); BandCondiNet counted; supplementary red team answered, 5 merges | review-round6 matrix_check and node_review issue 3; RP-099 T046-T047 |
| C16.json revised_claim, gaps, counterargument; claim-level CL-04..CL-07 (round redteam-RP-153-R2) | redteam-C16-R2 claim_verdict, claim_level_comment, strongest_counterargument, proposed_claim_wording; review-round6 claim_wording |

Six field bodies: 275 words (whitespace split, labels and **Response:** excluded); limit 275.

## Review round 7 (review-round7-C16.json, 2026-12-03)

| Node or record element | Source |
|---|---|
| Claim: 'genre specialist checks tempo hard, exceptions honoured' | review-round7 node_review issue 2; main 9f61236b genre_specialist.cpp:56-71 (met/missed), 181-200 and 327-343 (hard user tempo or stated exception -> 'excepted'), 497-545 (staged clamp candidate) |
| Warrant 'measurable performance parameters' and Response 'the claim is trivial' (2 words trimmed so the Claim fits) | word budget; meaning unchanged |
| Open items: 5 redteam-RP-153-R2 merges reviewed in round 7; tempo line with exact line ranges and the exception path | review-round7 node_review issue 5, code_check items 1-2 |
| C16.json revised_claim: head, Salem clause, tempo clause (staged, not applied), 'with overlapping intervals' | review-round7 wording_proposals revised_claim_head, revised_claim_salem, revised_claim_tempo; claim_wording issue 1; Makris 2022 Table 4 |
| C16.json gaps anchor sentence: MuseGAN and Salem et al. 2025 are symbolic works with shuffled or ground-truth anchors | review-round7 wording_proposals.gaps_anchor_sentence |
| C16.json counterargument: 'FAD (CLAP)'; 'fail to separate unconditioned output from real music' | review-round7 fixes_needed 3 and 6; COCOLA (ICASSP 2025, doi 10.1109/ICASSP49660.2025.10888146) |
| Node Warrant joining clause (RP-002 FR-002): 'Jointly, R3 gives measurement, R1-R2 responsiveness, R4 relative targets; none gives quality'; node words 282 -> 275 (node_words.py) | C16-R1..R4 revised_text; revised_claim ('settable and measurable', 'style- and tempo-relative', 'not quality') |

Six field bodies: 275 words (whitespace split, labels and **Response:** excluded); limit 275. Counts unchanged: 18 counted, 11 direct.
