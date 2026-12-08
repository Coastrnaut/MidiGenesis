# RP-180 referee report: computational creativity and composition practice (lens `cc`)

Simulated review (RP-180, task T013). This is not a real peer review. Machine-readable form: `review2/cc.json`.

## Reviewer and venue lens

I review as a referee for ICCC, CSMC (AI Music Creativity) or Computer Music Journal, with a background in composition
practice and in evaluating creative systems: value, novelty and typicality frameworks (Ritchie; SPECS; Boden's triad),
co-creativity, and the limits of symbolic metrics as creativity measures. My questions: does the paper know the
evaluation tradition of its field; what do its metrics actually measure; does its notion of musical form match what
composers and theorists mean; whose music does a plan-plus-engine system make; and is album coherence understood as
musicology understands it.

## Claims covered

C02, C03, C06, C13, C14, C15, C17, C18 (assignment in `specs/rp-180-review-wave-fact-audit/tasks.md`). Read in
`assertionoutline.md` (revised claims, all four reasons and arguments), `lit/CXX.json` (links, contrary entries,
wording logs), `redteam-register.md` and `counterarguments.md` (searched for my claims and for creativity, novelty and
typicality terms), manuscript Abstract, sec 1, 2.4, 2.6, 3.2, 3.3, 3.7, 5.7, 7-9 and Ethical considerations,
`peer-review/objections.md`, `peer-review/claim-strength.md` and the RP-179 mir, hci and ethics reports.

## Summary

The eight claims are careful about musical quality and creativity: sec 9 rules out any claim of better music, quality,
coherence or creativity, and the C06, C13 and C15 claim texts say the same. Most objections an MIR or HCI referee would
raise were answered in RP-179. Four points remain for this field.

1. **The computational-creativity evaluation tradition is absent (cc-01).** C13 argues "metrics are diagnostics, not
   quality measures" from the MIR metric-validity literature only. In CC this has been standard since Ritchie (2007),
   who separates typicality and quality and treats novelty as untypicality and innovation relative to an inspiring set.
   The useful statement is missing: every MidiGenesis metric that C13 and C15 discuss is a typicality measure against a
   tonal-pop norm, and none measures novelty or surprise.
2. **Typicality pressure across C15, C06 and C14 (cc-02).** Guard bands (C15), a revision loop that rejects regressions
   on guarded metrics (C06-R2) and Pareto ranking on five such measures (C14) together push output toward the reference
   norm. No novelty diagnostic balances them. Each claim concedes its own limits, but this combined effect is not stated.
3. **Form as a repetition schema (cc-03).** C17's "full-song targets" and C02's structure evidence are section sequence,
   recurrence, boundary convention, length and tonal tension. For composers and theorists, form also means formal
   function, contrast, development and a dramaturgic plan. At the pin, the MGL constructs for development and variation
   change no notes, and section.tension is read by no engine.
4. **Whose music is it (cc-06)?** C03 calls the engines realisers of an LLM's plan. The paper does not measure how much
   of the realised music the plan determines, as against the engine strategies and the hand-written genre preset. X8's
   recorded plans could answer this offline.

The paper also misses one direct study (Lattner, Grachten and Widmer 2018, JCMS) that supports C02-R1 and qualifies
C15-R1 (cc-10). C18's album literature is MIR and playlist work only (cc-08).

## Strengths

- No claim equates constraint satisfaction, metric gains or structure scores with musical quality or creativity (sec
  9; C06, C13, C15 claim texts).
- C13 and C15 concede the 12-TET, functional-tonality, chord-label and regular-metre assumptions, and C15 concedes
  that genre bands are calibrated on MidiGenesis's own output.
- C14 concedes that X7 did not meet its own condition: a median of 8 of 10 candidates were non-dominated, which is
  what chance gives.
- C02-R2 and C15-R2 separate recurrence from development and name Yin-Yang as the only listener test of development.
- C18 is labelled a design proposal, and the post-pin album layer is described as not evaluated.

## Major objections

### cc-01 (C13-R1; framing; new): the CC evaluation tradition is missing, and "diagnostic" should be named "typicality diagnostic"

C13 rests on Yang and Lerch, Lerch et al. and the FMD/FAD listener comparisons. It never cites the CC criteria for
judging generated artefacts:

- Ritchie (2007, full text) makes typicality and quality primitive ratings and decomposes novelty into untypicality and
  innovation relative to the inspiring set ("Essential Properties", repository pp. 6-7).
- Carnovalini and Roda (2020, full text, Sec 2.3 and 3.1) review Ritchie's criteria, SPECS and FACE. They note that many
  music generators aim to formalise a style or test rules rather than to be creative.
- Agres, Forth and Wiggins (2016; abstract only, the repository copy is behind a bot check) distinguish generative,
  feedback and reflective systems.
- A 2026 preprint (Rossignol et al., full text) proposes value, novelty and surprise metrics and states that it reports
  no validation against human judgement.

Against this background, C13's headline is not a contribution. The missing statement is that every metric discussed in
C13 and C15 is a typicality measure: chord-tone and consonance ratios, key and scale shares, groove consistency, motif
and form recurrence.

*Proposed answer (narrow):* add to the C13 claim: "In the terms of computational-creativity evaluation (Ritchie 2007),
every MidiGenesis metric is a typicality measure, an estimate of conformity to a tonal-pop reference; none measures
novelty or surprise, so passing a metric guard says nothing about creativity." Add two sentences to sec 2.4.

### cc-02 (C15-R1, also C06 and C14; construct validity; answer_insufficient, prior ethics-07): guards, revision and ranking jointly favour typical output

C15 makes the measures settable and checkable against bands. C06 revises until the checks pass, and the shipped reviser
rejects candidates that regress a guarded metric (C06-R2 argument). C14 ranks on five such measures. Taken together,
this is selection pressure toward conventional output within the chosen style, with no novelty or surprise measure
beside it. Three sources point to this risk:

- Ritchie (2007) notes that high novelty may lower typicality.
- Chemla-Romeu-Santos and Esling (2022, AIMC position paper, full text) argue that objectives that match a reference
  distribution bias generators toward "more of the same".
- Lattner et al. (2018, full text, Sec 6.2) found that musical quality improved when constraint influence was loosened
  (authors' judgement).

The paper's own C03-R3 already records that verifier-trained tunes stay far less varied than the corpus. The RP-179
answer to ethics-07 concerns the cultural frame (steering toward tonal idioms), not typicality within the frame, so it
does not answer this.

*Proposed answer (concede):* add to the C15 claim: "The bands are typicality bands: guarding them, rejecting candidates
that regress them (C06) and ranking on them (C14) favours output close to the reference norm, and no novelty or
surprise diagnostic is reported beside them." Add the same sentence to sec 8 item 4. Optionally, report an
untypicality diagnostic (distance from the genre band), labelled as a diagnostic only.

### cc-03 (C17, also C02; construct validity; new): form is operationalised as a repetition schema

C17's targets are recurrence within bounds, boundary conventions, per-section length and tonal tension. C02's evidence
measures repetition structure, boundary clarity and phrase similarity. Rohrmeier (2022, TISMIR, full text, Secs 3.1 and
3.4) lists overarching form, motivic and repetition structure and the dramaturgic plan among unsolved problems for
generation, and argues that a music-theoretical grammar is not sufficient for generation by itself. Lattner et al.
(2018) transferred a template's self-similarity but report that samples sometimes lacked appropriate transitions
between sections.

At the pin, development, variation and energy ramps change no notes, and section.tension is read by no engine (sec 3.2;
the C17-R4 argument concedes the tension field). So of C17's targets, only sequence, recurrence, boundary convention and
length are realised. C02-R2's development evidence has no counterpart in what the compiler realises.

*Proposed answer (narrow):* "Explicit section plans state full-song targets of a schematic kind (section sequence,
recurrence within bounds, boundary conventions, per-section length; tonal tension is stated and measured but not
realised at the pin) ... These targets operationalise form as a repetition schema; development, contrast and formal
function are not stated or checked, and MGL's development and variation constructs change no notes at the pin."

### cc-06 (C03; method; new): how much of the realised music the plan determines is unmeasured

A co-creativity referee asks first whether the LLM's plan or the engines and the hand-written preset make the music:
52 genre profiles, 292 strategies, and composite weights that encode the developers' preferences (sec 3.7). The paper
itself gives reasons for doubt:

- the prose parser mapped 18 of 23 non-default genres to one preset;
- 79 of 183 replayed plans carry constructs that change no notes;
- five of seven lead engines largely ignore the chord under each note (sec 3.3).

If realisations of different plans at the same preset are about as far apart as one plan across seeds, then "realiser
of a plan" overstates the plan's role. This can be measured offline from X8 with the existing metrics (between-plan
versus between-seed distance per preset), with no listening and no provider spend. Carnovalini and Roda (2020, Sec 3.1)
note that many generators formalise a style rather than realise an author's intent. The paper should show which of the
two MidiGenesis does.

*Proposed answer (concede, plus a planned analysis):* change the C03 claim to "... can serve as realisers of an LLM's
plan for the constructs they realise (79 of 183 replayed plans carry constructs that change no notes); how much of the
realised music the plan determines, as against engine strategies and the hand-written genre preset, was not measured."
Add a plan-sensitivity analysis of X8 to sec 5.9.

## Minor objections

- **cc-04 (C17-R1; framing; new).** Composers' practice is described as largely exploratory and emergent (Schiavio et
  al. 2020, abstract only). Rohrmeier (2022, Sec 3.4) places the creative achievement in discovering the formal idea
  rather than carrying it out. Say that plan-then-realise is one compositional strategy, not a model of how composers
  work. Proposed C17-R1 ending: "...; plan-then-realise is one compositional strategy, not a model of how composers
  work, and no study shows a plan beating the alternatives."
- **cc-05 (C17-R2; contrary evidence; new).** The recurrence upper bound rests on one trance study, a Museformer remark
  and text-decoder loops. Musicology of electronic dance music treats extended repetition as the aesthetic (Garcia 2005,
  MTO, full text). MidiGenesis's fallback preset is progressive_trance (C03-R1), so a single upper bound would penalise
  idiomatic output of that very style. Proposed: the bound is "set per style from a human corpus (in dance styles
  extended repetition is idiomatic; Garcia 2005)".
- **cc-07 (C14-R3; construct validity; already answered).** The concession that the similarity filters may not
  separate musically distinct candidates covers most of this. Two additions remain. First, "no music study" should read
  "no music selection test": novelty search and Pareto fitness have been used in evolutionary melody generation
  (Barbaresi and Roli 2022; Ponce de Leon et al. 2016; both abstract only). Second, all objectives and descriptors are
  typicality measures, so a retained set differs in conformity, not necessarily in musical character. CC's usual remedy
  is a novelty dimension relative to the inspiring set (Ritchie 2007).
- **cc-08 (C18-R2; missing comparison; new).** Popular musicology treats album coherence as a unifying thread that is
  musical, thematic or both. It analyses that coherence through lyric-music association, pattern completion, form,
  harmony and voice leading (Burns 2016, IASPM Journal, full text, pp. 94-95). The bible's constructs cover only part of
  the musical thread, and classic-v1 has no cited source. Proposed: concede both in the C18 claim.
- **cc-09 (C06; framing; already answered).** In Agres et al.'s typology the loop is an internal-feedback system with no
  reflective or value component, and a 2026 preprint warns that optimising checklist aggregates can raise surface
  conformance rather than creativity. C06 already claims nothing about musical quality; the only addition is cc-02.
- **cc-10 (C02-R1, C15-R1; supporting evidence missed; new).** Lattner, Grachten and Widmer (2018, JCMS; arXiv v4 read)
  imposed a template's self-similarity, tonality and metre as constraints on a trained C-RBM. On 102 samples per model,
  the constrained samples had higher information rate than unconstrained C-RBM, RNN-RBM and GRU-RBM samples, though
  below the 34 Mozart originals. The authors judged quality better with looser constraints. This is a further direct
  C02-R1 link (structure measure not perceptually validated) and a C15-R1 qualifier.

## Questions to the authors

1. Which methodology does MidiGenesis adopt: algorithmic composition as practice, design of compositional tools,
   computational modelling of a style, or a research instrument for LLM behaviour? Each implies different evaluation
   criteria.
2. Is any of the 110 metrics a novelty, untypicality or surprise measure, or are all of them typicality or conformity
   measures apart from the near-duplicate screen?
3. In X8, how far apart are realisations of different plans at the same seed and preset, compared with one plan across
   seeds?
4. Which MGL constructs that a composer would read as development or variation change notes at the pin, and how often
   did the 183 plans use those that do not?
5. Where does classic-v1 come from? Is the recurrence upper bound for the progressive_trance default the same as for
   other presets?
6. Would the authors report a first-person practice account (one composer, one stated brief, the session record)? This
   is a common evidence form at CSMC/AIMC and needs no participant study, but it may be excluded by the project's
   no-human-evidence rule.

## Grade proposals

Rubric from `peer-review/claim-strength.md`.

| Claim | Round 1 (after) | Proposal | Reason |
|---|---|---|---|
| C02 | B | B | Few, unreplicated, direct studies; Lattner et al. adds a direct link; development and dramaturgy untested (cc-03, cc-10). |
| C03 | B | C | Hold-by-construction and replay are design properties; complementarity untested; the plan's share of the realised music unmeasured (cc-06). B only with a plan-sensitivity measurement. |
| C06 | A | B | A only under the mechanical rule; in-domain evidence is one preprint; the typicality interaction is unstated (cc-02). |
| C13 | B | B | R1 conceded; CC evaluation tradition missing; "diagnostic" should become "typicality diagnostic" (cc-01). |
| C14 | B | B | Own condition not met; all objectives are typicality measures (cc-02, cc-07). |
| C15 | A | B | A only under the mechanical rule; own-output typicality bands; the effect of guarding them is unstated (cc-02). |
| C17 | B | B | R2 conceded; narrow "full-song targets" to schematic targets (cc-03); recurrence bound style-relative (cc-05). |
| C18 | C | C | Design proposal; album constructs cover part of what musicology calls album coherence; classic-v1 unsourced (cc-08). |

## Recommendation

**Major revision** for a CC or composition venue. Nothing needs new experiments with people or providers. cc-01,
cc-02, cc-03 and cc-08 are answered by wording and citations. cc-06 is either conceded or answered by an offline
plan-sensitivity analysis of the X8 records.

## Search record

- **Metered calls** (`tools/oa.py --pass review2 --who cc`): 37 calls in total, with no refusals.
  - 17 keyword searches. Two of them used a 2025-2026 year filter; the brief allows at most 20.
  - 3 citing-work chases, newest first, 25 per page:
    - W4395093993: Bhandari and Colton 2024, the structure review in the register;
    - W2569781171: Agres et al. 2016;
    - W1968754505: Collins et al. 2016, a contrary entry on C17-R2.
  - 17 free lookups.
- **Spend:** cc 0.0173 USD of the 0.10 USD cap. The pass total was 0.2842 USD at the end of my run (`oa.py --pass
  review2 budget`).
- **Seeds used** (`review2/citation-health.json`, recent citing works of the counted links of my claims): Aria-Structure,
  BeatEdit, MusicExtender, MuQ-Eval, Generative Psychometrics, "Perspectives on roles and rewards in new cocreative
  systems" (Collins et al. 2026, read in full; about remuneration and data creators, not used), "Beyond Static
  Benchmarks" (ACM copy behind a bot check), the Pachet and Roy 2026 commentary (no open-access copy), "Prompting
  Africa, hearing the West" (no open-access copy). Most seeds were already handled in RP-179 or the claim files
  (Aria-Structure, SFS, MuQ-Eval, Generative Psychometrics, How Far Back) and are not repeated as candidates.
- **Keyword searches:**
  - "quality diversity MAP-Elites music generation"
  - "evaluation of musical creativity musical metacreation systems"
  - "computational creativity evaluation novelty value music generation"
  - "symbolic music generation quality diversity novelty search evolutionary"
  - "composers creative process planning form sketches study"
  - "large language model music composition form structure plan evaluation"
  - "rule-based constraint music generation novelty diversity homogeneous output"
  - "musical form development contrast beyond repetition generated music evaluation"
  - "taking the models back to music practice generative transcription evaluation"
  - "concept album coherence song cycle analysis popular music"
  - "multi-objective evolutionary music composition Pareto front composer"
  - "co-creative music generation composers practice study language model"
  - "MAP-Elites melody illumination musical feature space"
  - "homogenization diversity AI generated music creativity large language models"
  - "typicality novelty inspiring set generated music Ritchie criteria"
  - "language model plans algorithmic composition engine hybrid symbolic music" (2025-2026)
  - "motivic development generation listeners evaluation symbolic music" (2025-2026)
- **Read in full** (downloads in `out/rp180/cc/`):
  - Ritchie 2007 (Aberdeen repository copy)
  - Carnovalini and Roda 2020
  - Rossignol et al. 2026 (preprint)
  - Lattner et al. 2018 (arXiv v4)
  - Rohrmeier 2022 (TISMIR proof PDF)
  - Garcia 2005 (MTO)
  - Burns 2016 (IASPM Journal)
  - Chemla-Romeu-Santos and Esling 2022 (arXiv)
  - Collins et al. 2026 (not used)
  - Herremans and Roy 2025 (position paper, not used)
  - AffectMachine-Pop (already in lit/C03.json, not used)
- **Abstract only** (bot check or paywall, no bypass attempted):
  - Agres, Forth and Wiggins 2016 (QMRO repository behind a JavaScript challenge)
  - Sturm and Ben-Tal 2017 (JCMS behind a bot check)
  - Schiavio et al. 2020 (SAGE behind a bot check)
  - Barbaresi and Roli 2022 (paywall)
  - Ponce de Leon et al. 2016 (not fetched)
  - Bodily and Ventura 2024 (AAAI OJS behind a bot check; not listed)
  - O'Neill and Loughran 2017, "Limitations from assumptions in generative music evaluation" (JCMS, cited by
    Rossignol et al.; not fetched; a lead for cc-01)
- **Refusals:** none.
