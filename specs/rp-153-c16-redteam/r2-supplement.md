# RP-153 supplementary round: blind red team for the replaced C16-R2

Date: 2026-12-03. Written before any R2 query was run (T016, FR-001).

Blind inputs read: `docs/lab/paper/scope.md`; from `docs/lab/paper/evidence/literature/C16.json` only `claim_text`, `revised_claim`
and C16-R2 `text` / `revised_text`. Not read until Phase 2: R2 links, contrary, note, argument_note, the C16 argument
node, review files and the first-round `redteam-C16.json`.

## R2 as now worded (summary of revised_text)

(a) Relations between generated parts can be measured. (b) The metrics move with how the parts are generated: chord
agreement 0.181-0.647 across representations under identical chord conditioning (symbolic); beat conditioning raised
beat F1 against a reference drum part 0.11 -> 0.34 (audio); listeners rated one conditioned model's rhythmic fit
slightly higher (symbolic, no unconditioned control). (c) Some symbolic cross-part metrics barely separate real from
randomly re-paired tracks, so each metric needs a shuffled or unconditioned baseline. (d) No study found measures onset
alignment between generated symbolic parts or tests rule-based role rhythms.

## Negation N2' (blind)

- **N2'a (validity)**: "Moving with the generation setup" is not evidence that a metric measures inter-part relations.
  Objective symbolic-music metrics often disagree with human judgement, are sensitive to representation and
  tokenisation (so variance across representations can be a measurement artefact, not a change in coordination), and
  saturate or can be gamed. A metric that moves is responsive, not valid. Evidence: metric-human correlation studies,
  evaluation surveys and critiques, representation-comparison studies.
- **N2'b (baseline failures)**: If cross-part metrics barely separate real from re-paired tracks, they lack
  discriminant validity; requiring a shuffle baseline concedes the instrument is weak. Evidence: studies where real
  data does not beat random/shuffled pairings, null or small effects of conditioning on cross-part metrics, metrics that
  do not move under conditioning.
- **N2'c (construct direction)**: More cross-part alignment is not better: syncopation, counter-rhythm, interlocking
  parts, hocket and call-and-response are idiomatic, and real ensembles are not onset-synchronous. A metric rewarding
  alignment is construct-invalid for coordination. Evidence: music-theory and ensemble-performance studies of
  interlocking/asynchrony; groove perception studies where moderate syncopation is preferred.
- **N2'd (gap statement)**: The "no study found" statement may be false: multitrack symbolic generators (e.g.
  drum/bass/accompaniment generation) report cross-track rhythmic or onset-based metrics (groove consistency, drum
  pattern, cross-track onset similarity). If so, R2 must cite and answer them. Evidence: multitrack symbolic generation
  papers with inter-track rhythm metrics.
- **N2'e (transfer)**: The audio beat-F1 result and a single listener rating do not establish symbolic metric
  validity; audio evaluation and listener ratings may diverge from symbolic metrics.

## Preregistered queries (R2 supplementary; OpenAlex primary, Crossref fallback; plus arXiv API)

Fallback if OpenAlex returns 429: Crossref, DataCite, the arXiv API and Europe PMC, recorded in the log.
Top 15 hits of the primary source per query are screened; arXiv API hits (top 15) are screened for ML queries.

1. objective evaluation metrics symbolic music generation correlation with human judgment
2. multi-track symbolic music generation inter-track evaluation metrics
3. accompaniment generation evaluation melody harmony consistency
4. multi-track music generation tonal distance drum pattern evaluation
5. rhythmic synchrony between instruments ensemble onset asynchrony
6. groove consistency metric drum bass generation
7. music generation evaluation shuffled random baseline comparison
8. evaluation of music generation systems survey limitations
9. objective metrics disagree with listening test music generation
10. interlocking rhythms syncopation counter-rhythm ensemble analysis
11. drum accompaniment generation conditioned on beat evaluation
12. chord-conditioned melody generation harmonic consistency evaluation
13. symbolic music representation tokenization comparison generation evaluation
14. Frechet distance music generation evaluation reliability

Stance is judged against R2 (opposes = evidence for N2'; supports = a cross-part metric validated against baselines or
humans and shown to move with conditioning; mixed = both; irrelevant = off-topic).
