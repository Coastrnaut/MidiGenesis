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
  edge unless their text states a dependence; C19 no edge.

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
