# RP-140 supplementary round: blind red team for the replaced C03-R3

Date: 2026-12-03. Written before any R3 query was run (T016, FR-001).

Blind inputs read: `docs/lab/paper/scope.md`; from `docs/lab/paper/evidence/literature/C03.json` only `claim_text`, `revised_claim`
and C03-R3 `text` / `revised_text`. Not read until Phase 2: R3 links, contrary, note, argument_note, closest_work, the
C03 argument node, review files and the first-round `redteam-C03.json`.

## R3 as now worded (summary of revised_text)

(a) Written musical constraints can be decided mechanically and reliably on symbolic output (validated verifiers,
proofs of rule adherence). (b) Zero-shot LLMs writing notes directly miss them as they accumulate (at most 0.089 of
four-constraint items; Llama-3.1-70B 0.630 -> 0.044; ComposerX range violations). (c) The same checks also apply to LLM
output and can train it (verifier reranking 0.637 at 64 samples; RL 0.797), so checkability belongs to written
constraints, not to procedural engines. (d) Checks certify compliance, not quality.

## Negation N3' (blind)

- **N3'a (decidability)**: Many of the constraints a brief states (key, harmony/requested chords, cadences, sections,
  form, voice leading) cannot be decided reliably from symbolic output alone. Automatic key finding, Roman-numeral and
  harmonic analysis, cadence detection and structural segmentation have substantial error, and expert annotators
  disagree. Formalising music theory rules is ambiguous and the rules conflict. So "mechanically and reliably" holds
  only for surface properties (tempo, metre, range, note counts, length), not for the musically relevant ones.
  Evidence: accuracy and inter-annotator agreement studies of harmonic analysis and segmentation; failure analyses of
  rule checkers; metric-validity critiques.
- **N3'b (accumulation)**: LLM misses are not an intrinsic property of note-writing LLMs. Larger models, reasoning
  models, structured prompting, or LLMs that write code or call tools satisfy constraints, so the degradation is
  model- and protocol-specific. Alternatively, multi-constraint degradation in general instruction following is not
  monotone in the number of constraints. Evidence: multi-constraint instruction-following benchmarks across model
  families; LLM music benchmarks where newer models pass; code-generating LLM composition.
- **N3'c (checks train LLMs)**: Verifier-trained or verifier-reranked LLM output is not a reliable route. Reward
  hacking, over-optimisation, diversity collapse and quality loss follow from optimising rule rewards, and best-of-N
  gains saturate or reverse under imperfect verifiers. Conversely, if (c) holds, R3 no longer supports C03: a checker
  plus an LLM gives checkability without any procedural engine, so R3 argues for checkers, not generators.
- **N3'd (compliance is not quality)**: conceded by R3 itself. The red team tests whether constraint-checked output is
  still poor (rule-compliant but low-rated), which would make checkability of little value to the claim.

## Preregistered queries (R3 supplementary; OpenAlex primary; (X) also Crossref)

Fallback if OpenAlex returns 429: Crossref, DataCite, arXiv listing pages, Europe PMC, recorded in the log.

1. automatic harmonic analysis symbolic music accuracy evaluation (X)
2. Roman numeral analysis inter-annotator agreement
3. music structure segmentation symbolic annotator disagreement
4. automatic detection of voice leading errors counterpoint rule checker
5. formalization of music theory rules ambiguity computational
6. large language model instruction following multiple constraints degradation (X)
7. large language model symbolic music generation constraint adherence
8. large language model music theory benchmark failure
9. reward hacking verifier reinforcement learning language model
10. reinforcement learning music generation music theory reward diversity
11. best-of-N sampling reranking imperfect verifier limitations
12. constrained decoding symbolic music generation hard constraints
13. large language model generates code to compose music
14. symbolic music generation evaluation metrics validity (X)

Stance is judged against R3 (opposes = evidence for N3').
