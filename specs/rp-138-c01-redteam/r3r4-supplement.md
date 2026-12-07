# RP-138 supplementary round: blind red team for the reworded C01-R3 and C01-R4

Date: 2026-12-03. Written before any R3/R4 supplementary query was run (T016, FR-001).

Blind inputs read: `docs/lab/paper/scope.md`; from `docs/lab/paper/evidence/literature/C01.json` only `claim_text`, `revised_claim`
and C01-R3 / C01-R4 `text` / `revised_text`. Not read until Phase 2 (T019): R3/R4 links, contrary, note,
argument_note, open_items, the C01 argument node, the C01 section of counterarguments.md, review files and the
first-round `redteam-C01.json` (whose R3/R4 covered the earlier wording: seeded execution and localized edits).

Checklist gate: `checklists/research-rigor.md` is reviewer-owned and unchecked (0/23), as it was for the first round;
documented default per the brief ("run straight through"): proceed.

## R3 as now worded (summary of revised_text)

A typed plan is the step where a prose brief becomes explicit, checkable targets. The step can be performed and
measured, but it is lossy: the planner LLM governs how well the score matches the prompt (Text2Score key match 97.41%
with GPT-5.1, 88.89% to 69.26% with weaker planners); a trained text-to-attribute extractor reaches 75.88-78.11% on
musician-written briefs (MuseCoco); outside music, LLMs translate requirements into formal specifications in
44.4-77.7% of cases (nl2spec; NL2TL). Once targets are explicit they can be checked automatically
(MusicConstraintBench; C06). Original text added: verification against explicit targets raises delivered adherence.

## Negation N3 (blind)

- **N3a (the step is too lossy to help)**: turning prose into explicit targets is unreliable enough that a
  plan-mediated pipeline compounds errors (cascade/error propagation). Extraction accuracy of roughly 45-78% on real
  text means a large share of briefs get wrong targets, which are then realised faithfully. A direct or end-to-end
  model that reads the prose has no such bottleneck and can match or beat it. Evidence: pipeline-versus-end-to-end
  comparisons, error-propagation studies, NL-to-formal-specification and text-to-SQL error analyses, and text-to-music
  systems without an explicit attribute layer that reach comparable adherence.
- **N3b (explicit targets misrepresent the brief)**: briefs are ambiguous or underspecified. Explicit targets keep
  only what is formalisable, so checking against them is checking against a proxy (Goodhart/specification gaming), and
  "adherence" becomes adherence to the extractor's reading. Evidence: requirement ambiguity studies,
  underspecification in LLM prompts, proxy-metric critiques.
- **N3c (measurement validity)**: extractor/planner accuracy is measured on templated or synthetic text, small
  samples, or with a single annotation, so the "measurable step" is measured poorly. Evidence: benchmark validity
  critiques for NL-to-spec, distribution shift from template to real text.
- **N3d (verification does not raise delivered adherence)**: checking against targets does not help unless something
  can repair the output. LLM self-verification and self-correction are unreliable, and verify-and-retry loops yield
  small or no gains. Evidence: self-correction null results, verifier-loop limitations.

Stance is judged against R3 (opposes = evidence for N3; supports = evidence that the prose-to-targets step is
performable/measurable and that checking explicit targets raises adherence; mixed = both).

## R4 as now worded (summary of revised_text)

Learned generators given explicit attributes realise them unevenly: poorly for key and chords, near ceiling for tempo
and metre (MuseCoco: key 57.42%, tempo 92.71%, time signature 99.14%; MuseBarControl: bar-level chords 40.63% base,
65.27-78.33% after training). Properties that symbolic code enforces reach near ceiling by construction (twelve-tone
harness 99.4% vs 58.3%). A deterministic compiler for key, metre, tempo and chords is designed to remove the gap where
it is large. Conceded: no head-to-head study, extractor error unmeasured, trained generators narrow the gap (NotaGen;
MusicRLVR).

## Negation N4 (blind)

- **N4a (the gap is closing or small)**: current controllable symbolic generators realise key and chord conditions at
  high rates (chord-conditioned, bar-level, RL- or preference-fine-tuned models, LLMs fine-tuned on symbolic music), so
  the "large gap" is a property of older or base models. Evidence: recent attribute/chord-control accuracy results.
- **N4b (by-construction realisation also comes from learned models)**: constrained decoding, inference-time
  constraint enforcement and infilling with hard constraints give learned generators exact field satisfaction. A
  deterministic compiler is therefore not the only, nor the distinctive, way to close the gap. Evidence: constrained
  sampling and hard-constraint symbolic music generation.
- **N4c (by construction trades away other things)**: rule-based or algorithmic realisation of fields satisfies the
  field trivially but yields lower musical quality, diversity or naturalness than learned models. "Removing the gap" on
  one axis while losing on others is not an adherence win for the pipeline as a whole. Evidence: comparisons of
  rule-based/algorithmic and learned composition, and algorithmic-composition surveys on limitations.
- **N4d (measurement validity)**: the realiser gap is measured with automatic attribute classifiers (key finding,
  chord recognition) whose own error is large, so part of the "gap" is measurement error. Evidence: key-finding and
  chord-recognition accuracy on symbolic music.

Stance is judged against R4 (opposes = evidence for N4; supports = evidence that learned realisers miss explicit
attributes, especially key/chords, or that code-enforced fields reach ceiling; mixed = both).

## Preregistered queries (OpenAlex primary; (X) also Crossref)

Fallback if OpenAlex returns 429: Crossref, DataCite, arXiv API and Europe PMC, recorded in the log.

### R3

1. natural language to formal specification large language model accuracy (X)
2. text-to-music generation natural language description attribute extraction (X)
3. pipeline versus end-to-end error propagation natural language processing
4. large language models cannot self-correct self-verification limitations
5. requirements ambiguity natural language formalization
6. text-to-SQL large language model error analysis
7. underspecified prompts large language model ambiguity
8. text-to-music prompt adherence evaluation benchmark
9. large language model planning symbolic music generation text description
10. reward hacking proxy metric specification gaming survey

### R4

1. controllable symbolic music generation chord conditioning accuracy (X)
2. attribute control accuracy symbolic music generation (X)
3. key detection algorithm accuracy symbolic music evaluation
4. constrained sampling symbolic music generation hard constraints
5. rule-based algorithmic composition versus deep learning comparison
6. reinforcement learning fine-tuning symbolic music generation control
7. text-to-MIDI generation evaluation
8. bar-level control music generation fine-tuning
9. controllable music generation survey limitations
10. algorithmic composition survey
