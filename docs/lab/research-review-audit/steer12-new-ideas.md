# New ideas for steering round 2 (steer.md 12.3 input)

Research, 2026-12-09. Doc-only. These ideas are new against OPP-01..27 (steer.md 12.2.3) and N1-N5
(steer12-research-input.md section 5). Owner constraints hold for all: no manual DAW steps (REAPER scripts are fine),
no participant study, no neural model training, no copied songs or artist imitation, offline default, metrics are
guards, not quality.

Citation status: "Crossref" means checked on api.crossref.org on 2026-12-09. "registered" means already in
docs/lab/paper/sources.csv or the docs/lab/pdf cache. "unverified" means not yet checked (owner deadline cut the check).

## Ranked list

| Rank | Idea | Type | Size | Cost | Placement |
|---|---|---|---|---|---|
| 1 | Planted-defect calibration of the AI critique roles | experiment | M | $0 (local Qwen) | new; uses MG-1045, MG-1046 |
| 2 | Deterministic constraint repair before an LLM repair turn | product + experiment | M | $0 | fold into MG-1057 / MG-1101; new experiment |
| 3 | Metamorphic relation tests for generators and export | experiment (test) | S | $0 | fold into MG-1103 / MG-1037 |
| 4 | Declared form vs realized form audit | experiment | S | $0 | fold into MG-1054 / MG-1066 |
| 5 | Prompt caching and batch route for album and full song | product | M | saves spend | fold into MG-1109 / MG-1079 |
| 6 | Hook diversity and homogenization guard | experiment + product | M | $0 | new; near MG-1072 |
| 7 | Instrument playability profiles | product | M | $0 | fold into MG-1055 |
| 8 | Energy arc vs realized tension and density audit | experiment | M | $0 | fold into MG-1066 / MG-1063 |
| 9 | Take-lane alternatives export to REAPER | product | M | $0 | fold into MG-1040 / MG-1090 |
| 10 | Output format experiment: MGL vs ABC vs note list | experiment | S | $0 (local Qwen) | new |
| 11 | Brief paraphrase robustness | experiment | S | $0 (local Qwen) | new; near OPP-27 |
| 12 | Qwen draft, Claude review cascade | experiment | M | paid, needs a new cap (suggest <= 10 USD) | new; after MG-1078..1081 |
| 13 | Personal style profile from the user's own MIDI | product | M | $0 | new, after POP-06 |

Ranking rationale: safety of musical claims first (1-4 check that what the product says is true, all $0), then cost
and musician value (5-9), then cheap design experiments (10-11), then items with spend or imitation risk (12-13).

## 1. Planted-defect calibration of the AI critique roles

- Musician value: the critique role tells a musician what is wrong with a song. If it misses real defects or
  invents false ones, the musician wastes time or trusts bad advice.
- Evidence: self-critique and tool critique work only in some settings. Saunders et al. 2022 (registered);
  Gou et al. CRITIC, ICLR 2024 (registered); Tyen et al. 2024, "LLMs cannot find reasoning errors, but can correct
  them", arXiv 2311.08516 (unverified).
- Method: take original generated songs. Plant known defects with the native tools: a wrong chord tone on a strong
  beat, a bass note clashing with the chord, a lead out of declared range, a hanging note, a lost hook repeat in the
  chorus. Keep clean controls. Ask the critique role (local Qwen) to find problems. Score detection rate per defect
  type and false alarms on clean songs, by location (bar and track). Predeclare the defect set and the matching rule.
- Risks: matching critique text to a location is fuzzy (use the located-finding schema); planted defects may be
  easier than real ones.

## 2. Deterministic constraint repair before an LLM repair turn

- Musician value: fewer failed or truncated plans, faster results, and less spend. Hard rules (range, lock, meter,
  chord tone on strong beats) get fixed the same way every time.
- Evidence: Pachet and Roy 2011, "Markov constraints: steerable generation of Markov sequences", Constraints,
  doi 10.1007/s10601-010-9101-4 (Crossref). Herremans and Chew 2019, "MorpheuS: generating structured music with
  constrained patterns and tension", IEEE Trans. Affective Computing, doi 10.1109/TAFFC.2017.2737984 (Crossref;
  local search repair with fixed patterns).
- Method: a small native repair step for hard violations only (move a note by the smallest interval into range or
  onto a chord tone, never inside locks; refuse when no repair keeps locks). Offline experiment on the N3 failure
  corpus: share of failures fixed by native repair alone, by one LLM turn, by both; unintended changes outside the
  fault.
- Risks: repair may flatten intentional dissonance (keep advisory items untouched); hides model weakness if not
  reported separately.

## 3. Metamorphic relation tests for generators and export

- Musician value: catches silent bugs that no single golden file catches, for example a key change that shifts the
  rhythm, or a tempo change that moves notes.
- Evidence: Chen et al. 2018, "Metamorphic testing: a review of challenges and opportunities", ACM Computing Surveys,
  doi 10.1145/3143561 (Crossref).
- Method: declare relations and test them on original fixtures with fixed seeds. Transposing the brief key by k
  shifts pitches by k and leaves onsets equal (where the strategy claims transposition invariance). Tempo change
  leaves ticks equal. Export then import is identity on notes. Locking a track and regenerating others leaves it
  byte-equal. Reports which strategies hold which relation; failures become tickets.
- Risks: some strategies are not meant to be invariant; each relation must be declared per strategy, not assumed.

## 4. Declared form vs realized form audit

- Musician value: a song labelled verse-chorus-verse-chorus should actually repeat its chorus material. Producers
  rely on repeated sections to arrange in the DAW.
- Evidence: Dai, Zhang and Dannenberg 2020, hierarchical structure in popular music, arXiv 2010.07518 (registered,
  in the pdf cache). Foote 1999, "Visualizing music and audio using self-similarity", ACM Multimedia,
  doi 10.1145/319463.319472 (Crossref). Yang and Lerch 2020, doi 10.1007/s00521-018-3849-7 (Crossref).
- Method: build a bar-level self-similarity matrix from actual notes per role. Check that sections with the same
  label are more similar than sections with different labels, and that the hook recurs where declared. Report per
  song, as a guard. Run on RC1 MIDI-lane songs and the pop slice.
- Risks: similarity measure choice; varied repeats are intended. Predeclare the measure and thresholds.

## 5. Prompt caching and batch route for album and full song

- Musician value: musicians pay for their own API use. Album runs repeat the same album bible and system prompt
  across many role calls.
- Evidence: Anthropic official API docs on prompt caching and the Message Batches API (unverified in this pass;
  check prices and limits before use).
- Method: mark the stable prefix (system prompt, album bible, tool list) for caching; offer an opt-in overnight batch
  mode for non-interactive album stages. Keep consent, caps, no resend and announced fallback. Measure cost per
  album on mock first, then on an approved run.
- Risks: cache misses from small prefix changes; batch latency; batch must not break the no-automatic-resend rule.

## 6. Hook diversity and homogenization guard

- Musician value: LLM and rule generators tend to give similar hooks across seeds and songs. An album with near-copies
  of one hook is weaker, and a musician wants real options.
- Evidence: Anderson, Shah and Kreminski 2024, "Homogenization effects of large language models on human creative
  ideation", Creativity and Cognition, doi 10.1145/3635636.3656204 (Crossref). MelodySim 2025 (registered).
- Method: measure melodic and rhythmic similarity between hooks across seeds, across candidate sets and across album
  tracks. Report the share of near-duplicates. In the product, mark near-duplicate candidates and album tracks
  (advisory). Experiment compares diversity across recipes and providers.
- Risks: diversity is not quality; similarity threshold choice.

## 7. Instrument playability profiles

- Musician value: notes a real player or a sample library cannot play break the DAW handoff (out-of-range notes are
  silent in many libraries; drum parts need more than four limbs).
- Evidence: Parncutt et al. 1997, "An ergonomic model of keyboard fingering for melodic fragments", Music Perception,
  doi 10.2307/40285730 (Crossref).
- Method: a small profile per target (range, max polyphony, hand span for keys, limbs for drums, keyswitch zone to
  keep free). Inspector reports violations by bar and note; optional repair through scoped regeneration.
- Risks: profiles must be original data, not vendor files; keep advisory unless the user marks a profile as hard.

## 8. Energy arc vs realized tension and density audit

- Musician value: builds, drops and choruses should rise and fall as planned.
- Evidence: Herremans and Chew 2019, MorpheuS, doi 10.1109/TAFFC.2017.2737984 (Crossref). Herremans, Chuan and Chew
  2017, "A functional taxonomy of music generation systems", ACM Computing Surveys, doi 10.1145/3108242 (Crossref).
- Method: compute per-bar note density, register span, velocity and a simple tonal tension proxy from actual notes.
  Compare with the declared energy curve by rank correlation per song. Guard only.
- Risks: tension proxies are rough; report as descriptive.

## 9. Take-lane alternatives export to REAPER

- Musician value: the musician chooses between alternatives inside the DAW, where they work.
- Evidence: REAPER ReaScript API (already cited in the Round 8 plan section 3.5).
- Method: export alternatives of one section as aligned files plus manifest; a REAPER script imports them as takes of
  one item at the same origin. Qualification by script with the existing independent comparator.
- Risks: host behavior differs by version; no Ableton claim.

## 10. Output format experiment: MGL vs ABC vs note list

- Musician value: fewer invalid plans and better constraint completion from the AI roles.
- Evidence: ChatMusician, arXiv 2402.16153 (registered; ABC notation for LLMs). Zhou et al. 2024, LLM music
  understanding and generation, arXiv 2407.21531 (in the pdf cache).
- Method: same briefs and seeds on local Qwen; ask for MGL, ABC, or a JSON note list; convert all to notes natively.
  Measure parse validity, constraint completion and repair turns.
- Risks: prompt length differs by format; match token budgets.

## 11. Brief paraphrase robustness

- Musician value: musicians phrase requests in many ways; the result should not depend on wording.
- Evidence: Sclar et al. 2024, sensitivity of LLMs to prompt formatting, arXiv 2310.11324 (unverified).
- Method: three paraphrases per original brief, same musical intent; local Qwen; measure change in actual-note
  constraint completion between paraphrases.
- Risks: paraphrases may change intent; write them before runs and freeze.

## 12. Qwen draft, Claude review cascade

- Musician value: lower cost per song with a local first draft.
- Evidence: Chen, Zaharia and Zou 2023, FrugalGPT, arXiv 2305.05176 (unverified).
- Method: arms on matched briefs: Qwen only, Claude only, Qwen draft plus one Claude review. Measure constraint
  completion, failures and cost. Needs a new owner cap and the MG-1078..1081 safety work first.
- Risks: spend; provider drift; no quality claim.

## 13. Personal style profile from the user's own MIDI

- Musician value: defaults that match the musician's own habits (range, density, chord vocabulary, tempo).
- Evidence: none specific checked in this pass (unverified).
- Method: descriptive statistics from MIDI the user declares as their own; they set recipe parameters. No training.
- Risks: artist imitation if users import other people's songs; require an ownership declaration, keep only
  statistics, never note sequences.
