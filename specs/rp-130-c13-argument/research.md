# Research: Argument node C13

Phase 0 decisions (read-only review of `lit/C13.json`, `claim-evidence-matrix.csv`, `counterarguments.md` § C13,
`experiments.md`, `argument-map.md`, 2026-12-03).

## D1 Final wording
- **Decision**: "Symbolic metrics are diagnostics, not universal measures of musical quality: each captures a selected
  construct, is interpretable only against a matched genre or corpus reference with its uncertainty, and can be
  exploited under strong optimisation; some metric sets agree with listeners in narrow settings."
- **Rationale**: distilled from the revised claim; no new content.

## D2 Warrant
- **Decision**: R1 (selected constructs) removes the inference from one metric to overall quality; R2 (reference
  dependence) removes universal target values; R3 (exploitability) removes metrics as optimisation targets; R4
  (uncertainty, missingness) removes unqualified point comparisons. A universal quality measure would need all four
  properties absent, so the four jointly entail the diagnostic reading.
- **Rationale**: passes "why?" (each reason answers why not universal) and "because" (claim, because R1..R4).

## D3 Qualifiers
- **Decision**: directional agreement with listeners in narrow styles (conceded); R2 encoding effect not established;
  R3 risk bounded for small candidate pools; R4 missingness evidence non-music; MidiGenesis metrics not perceptually
  validated; music-direct links: R1 2, R2 2, R3 1, R4 1 (counted).

## D4 Strongest counterargument
- **Decision**: metric bundles agree directionally with listening tests (Jazz Transformer; Sequence Tutor; partial Yang
  and Lerch). Concede: "diagnostic" is not "unrelated to quality". Rebut: agreement is directional, in narrow styles,
  against matched references, without computed correlations in the Jazz Transformer case, so it does not make any
  metric universal.
- **Rationale**: umbrella rule (defeats R1 and weakens R3/R4 if true; has music evidence).

## D5 Experiments
- **Decision**: X6: 5 of 5 testable pitch metrics behaved as their constructs predict under perturbation, 2
  preregistered expectations were misassigned, velocity invariance partly failed, and only 39 of 110 metrics were
  reported through the CLI (bears on R1, R4; construct checks only). X7: the composite kept non-dominated candidates at
  the random-ranking rate (bears on reading one score as quality; feeds C14). X1-X5 do not bear on C13.
- **Rationale**: experiments.md; own data are not literature support.

## D6 Edges
- **Decision**: qualifies C05 and C06 (tool diagnoses and critique rest on diagnostic metrics; `argument-map.md`
  "C05, C06 → C13"); supports C14 (no single score stands for quality, so trade-offs are kept); with C19 sets what may
  not be concluded (P5). Each checked against the other claim's current text in Phase B; failures dropped with reason
  in `trace.md`.

## D7 Pending links
- **Decision**: links merged by RP-086..RP-089 are not cited as support; NotaGen and Wu et al. may be named as
  "pending re-review" only in the R3 qualifier.
