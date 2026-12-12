# R08 full reads: seven priority works and the SeraEdit re-read

Status: PREP, research, 2026-12-09. Follows r08-novelty-prep.md (research/paper:docs/lab/research-review-audit/r08-novelty-prep.md) section 7 items 1 and 2. It
reads in full the seven works that section 7 put first, re-reads SeraEdit sections 3.1-3.2, and drafts register rows
so the 400 USD study protocol (P06) may cite them once the rows are integrated. Nothing here is registered. No RC1
outcome was read. `sources.csv`, `sources.json` and the claim JSONs were not edited: the rows below are drafts for the
integrate tools.

## 1. How the works were read

- Date 2026-12-09. Official open full text only: arXiv abstract pages and arXiv HTML (experimental) full text, and the
  IJCAI proceedings page (its HTML extraction of the version of record). No PDF was downloaded and no paywall was
  bypassed.
- MIDI-GPT: the AAAI OJS page (doi:10.1609/aaai.v39i2.32138) refused automated access (bot check), so the AAAI
  version of record was not read. The arXiv v2 (comment "AAAI 25") was read in full instead. Locators refer to arXiv
  v2.
- SeraEdit: ScienceDirect returned 403 to an automated request. The re-read used the register's own hash-verified
  copy of the author's R1 manuscript (Zenodo deposit doi:10.5281/zenodo.23117392, cache file
  `docs/lab/pdf/zenodo-23117392-seraedit_softwarex.md`), as the register row already records.
- Reading was by section; numbers below are from the text and tables, with section numbers. Where a figure could only
  be read from a plot, this file says so.
- Access classes used: **A** arXiv HTML full text of the stated version; **P** publisher or proceedings open HTML;
  **R** register cached author manuscript.

## 2. Summary

| Work | Access | Read | Narrows an R08 statement? |
|---|---|---|---|
| SMEBENCH (arXiv:2610.36715) | A, v1 | full (main text; last ~15% of the HTML, appendix tail, not read) | **Confirms, does not widen.** Separate preservation and target endpoints exist, but on audio, with learned audio metrics; no system output is scored as symbolic notes |
| MuseCPEval (arXiv:2512.14629) | A, v2 | full | **Narrows less than the prep said.** Its preservation metrics are audio-domain; validation is small (11 valid listeners, 4 items per facet). D2 still cannot claim "preservation metrics for music editing" as new; a note-exact preservation count on realised MIDI is not in it |
| Not that Groove (arXiv:2505.08203) | A, v2 | full | **Narrows less than the prep said.** Its unit tests check request constraints only, not preservation of unrequested material, and were checked against one drummer on 31 development items. Q2 wording must change (section 4.3) |
| Composer's Assistant 2 (arXiv:2407.14700) | A, v1 | full | **Yes, confirms D2 narrowing.** Track-measure infilling with unselected items unchanged, conditioned on all unmasked tracks, with density, pitch and rhythm controls. C's implicit context (other tracks, neighbouring bars) is standard; only explicit declared context to a native rule generator under exact enforced locks remains |
| MIDI-GPT (doi:10.1609/aaai.v39i2.32138) | A, arXiv v2 (AAAI page not reachable) | full | **Yes, confirms D2 narrowing.** Bar- and track-level infilling conditioned on past, current and future bars, with attribute controls. No context vs no-context contrast and no preservation count |
| At Equal Inference Cost (arXiv:2609.04217) | A, v1 | full | **Yes for role claims (D1 if W = `aisong`); no for D2.** Identity flag: the v1 stamp (25 Jun 2026) does not match the id's month (2609 = September 2026). Cite only with that caveat, or rely on arXiv:2604.02460 already in the register |
| MMM-C (doi:10.24963/ijcai.2023/640) | P | full | **Weakly, D2 option (3) only.** A usability and acceptance study of selection-and-regenerate in a DAW (n = 18); users found control hard. Not a keep/edit preference of outputs, no preservation measure |
| SeraEdit re-read (doi:10.1016/j.softx.2026.103158) | R | sections 3.1-3.2 | **Leaves D1's matched-budget and fresh-brief gaps open** (SeraEdit states it is not an equal-call-budget comparison and uses development tasks that overlap its pilots). Wrong refusal should be a D1 secondary (section 4.8) |

## 3. Works

### 3.1 SMEBENCH (Cervera et al.)

- **Identity.** Matthieu Cervera, Francesco Paissan, Micael Antunes, Mirco Ravanelli, Ricard Marxer, Cem Subakan.
  "SMEBENCH: Benchmarking Neural Music Editing with Synthetized MIDI Edits". arXiv:2610.36715v1, submitted 27 Oct
  2026, only version. No venue comment. arXiv non-exclusive licence. Access A (HTML v1).
- **What it tested.** A benchmark for neural (audio) music editing. Twelve operations in four families,
  instrumentation (7), articulation (2), dynamics (2), pitch correction (1) (sec. 3.1). Edits are applied to MIDI
  excerpts from MIDICaps (10 s crops), then source and target are rendered with FluidSynth and one shared SoundFont;
  dynamics are applied as audio gain envelopes (sec. 3.1, App. B-D). 11,160 pairs; balanced test split 3,600 (300 per
  operation); real-audio complement SME-Real, 416 pairs from 107 MoisesDB tracks (sec. 3.3). Measures (sec. 4.2):
  source preservation as CLAP-Audio similarity and LPAPS distance to the source; target agreement as the same two
  against the paired target; textual compatibility as CLAP-Text; Audiobox Aesthetics as a no-reference quality guard;
  identity and ground-truth anchors. Six systems: SDEdit, DDIM inversion, ZETA, VCI, SteerMusic (shared AudioLDM2
  backbone) and MusicGen as a non-inverting baseline (sec. 4.3). Listening check of the dataset itself: 17
  participants, 9 completed all trials, 236 trials, five-point scales (sec. 4.1, App. E).
- **Results relevant to D1/D2.** Rankings depend on the metric: under caption conditioning CLAP-Text favours MusicGen
  (0.350) while both target-reference metrics favour SteerMusic; under instruction conditioning CLAP-Text favours VCI
  and the target metrics favour ZETA (sec. 4.3, Table 3). Three operations fell below the scale midpoint on
  instruction alignment in the dataset listening check (App. E). In the authors' words, "the metric used to rank a
  system can materially change the conclusion" (abstract).
- **Limitations (sec. 5, 4.1).** Sim-to-real gap; twelve MIDI-expressible operations only; some edits barely audible;
  filters and judge depend on pretrained models (Qwen family for captioning and judging, possible correlated errors);
  edits are not bijective, so a paired target is one valid answer among several. No system output is scored as
  symbolic notes: MIDI is only the layer used to build ground truth.
- **Narrowing.** Confirms the prep: preservation and target agreement as separate endpoints are not new, and the
  rank-flip finding supports fixing the primary endpoint before outcomes (D2's pilot-then-register step). It does not
  narrow D1 or D2 further: its preservation measures are learned audio similarities against a rendered source, not
  counts of locked notes on realised MIDI. The prep phrase "for audio editing" is accurate and should stay.

### 3.2 MuseCPEval (Vishe et al.)

- **Identity.** Yash Vishe, Eric Xue, Xunyi Jiang, Zachary Novack, Junda Wu, Julian McAuley, Xin Xu. "Evaluating
  Music Context Preservation: A Multi-facet Framework for Music Editing Systems". arXiv:2512.14629, v1 16 Dec 2025,
  v2 18 Aug 2026 (read). Comment "Accepted by ISMIR 2026". CC BY 4.0. Access A (HTML v2). The ISMIR 2026 proceedings
  version was not looked up; cite v2 with the comment until a proceedings DOI is found.
- **What it tested.** Ten metrics in four facets (sec. 2): Harmony (circle-of-fifths key distance from
  Krumhansl-Schmuckler keys; chroma cosine; chroma DTW similarity), Rhythm and meter (tempo difference with octave
  folding; beat F-measure at 70 ms via mir_eval; beat information gain), Structure (pairwise segment F-measure and
  adjusted Rand index from msaf segmentation), Melody and motif (a chroma DTW "contour" similarity and MotifRecall,
  the share of reference pitch-interval 3-grams that reappear). All metrics are computed on rendered audio (sec.
  3.1). Objective validation: 50 Lakh MIDI files x 10 controlled edits = 500 pairs, rendered with FluidSynth (sec.
  3.1, App. B). Human study: 33 responses, 11 kept after sanity checks, 4 items per facet, a forced choice of which of
  two edits deviates more on the named facet (sec. 3.2, App. C). Case studies on MusicMagus, ZETA, AP-Adapter and
  Instruct-MusicGen with differing setups (sec. 4).
- **Results relevant.** Most metrics move in the expected direction under the planted edits (Table 2), but
  structure metrics also drop under non-structural edits (ARI 0.30 for a +7 semitone shift), which the authors trace
  to segmentation. Metric-human agreement (Table 3): harmony 65.9%, rhythm 100%, structure 65.9%, melody 45.5%, on 44
  judgements per facet (11 x 4; our inference from the percentages). No significance tests. Its self-description is
  "the first MuseCP evaluation framework" (abstract).
- **Limitations.** No limitations section; from the text: small edit set and small human study, melody facet hard to
  quantify, segmentation sensitivity, task design confounds in one case study. Only MotifRecall is defined on notes
  and could run on symbolic data; the paper does not apply it to MIDI.
- **Narrowing.** Narrows less than the prep said. D2 still cannot claim "preservation metrics for music editing" as a
  new idea, and the facet list is the right checklist before a continuity endpoint is defined (prep item 4). But its
  validation is audio-domain and small, and it has no exact count of protected notes. The prep sentence "already
  defines and validates preservation metrics for music editing" should read "defines audio-domain preservation
  metrics for music editing, checked on 500 planted pairs and a small listener check". For a D2 continuity endpoint,
  MotifRecall (interval 3-gram recall) is the one facet metric that transfers to symbolic notes; if D2 uses a motif
  measure, cite it as the closest prior definition.

### 3.3 Not that Groove (Zhang)

- **Identity.** Li Zhang. "Not that Groove: Zero-Shot Symbolic Music Editing". arXiv:2505.08203, v1 13 May 2025, v2
  5 May 2026 (read). No venue comment. CC BY-SA 4.0. Access A (HTML v2).
- **What it tested.** Zero-shot editing of one-bar 4/4 drum grooves written in a six-line, 16-step text grid
  ("drumroll"), convertible to MIDI (sec. 2, 3.3). Benchmark: a development set of 31 groove-instruction tuples
  written and labelled by a professional drummer-producer, and a test set of 1,116 tuples made by templating
  instructions over 8 seed grooves in 8 genres (sec. 3.2, Table 1). The groove source and licence are not stated. Each
  item has a unit test, a Boolean combination of symbolic checks such as "instrument X hits at step Y", described as
  necessary but not sufficient (sec. 3.2). Models: the text says eight LLMs but names five (GPT-4.1-nano, GPT-4.1-mini,
  two DeepSeek-R1-Distill-Llama models, QwQ-32B); zero-shot prompting with free reasoning; no token budget reported
  (sec. 3.3, 4.1). Listening check: one professional drummer labelled all development outputs bad/ok/good (31 items
  per model) (sec. 3.2, 4.2).
- **Results relevant.** Best success on the unit tests is 68% (abstract; the body and figure disagree on whether
  that is GPT-4.1 or GPT-4.1-mini). Unit-test validity against the drummer: true-positive rate 89%, true-negative rate
  94% (sec. 4.2); no agreement statistic. A swing request was "passed" by an output reduced to two notes, so the test
  accepted an edit that lost the genre (sec. 4.3). Key sentence: "the top-performing model achieving a 68% success rate
  on our automated unit tests" (abstract).
- **Limitations (sec. 5).** One bar, drums only, no triplets or swing in the notation; minimal tests; 31 development
  items; one annotator. The abstract's "thousands of drum grooves" is 1,116 templated tuples over 8 seed grooves in the
  body.
- **Narrowing.** Narrows less than the prep said. It shows automated symbolic tests of LLM edit success, checked
  against one expert, so Q2 cannot claim symbolic test oracles for music edits as new. It does not test preservation of
  unrequested material, and it does not check an independent implementation against a product. The prep's "checked
  against musicians" must become "checked against one professional drummer's labels on 31 development items". Its
  swing example is a useful warning for D1's E endpoint: a constraint test can pass an edit a musician would reject.

### 3.4 Composer's Assistant 2 (Malandro)

- **Identity.** Martin E. Malandro. "Composer's Assistant 2: Interactive Multi-Track MIDI Infilling with Fine-Grained
  User Control". arXiv:2407.14700v1, 19 Jul 2024, only version; comment "To be published in ISMIR 2024". CC BY 4.0.
  Access A (HTML v1). The ISMIR 2024 Zenodo DOI was not looked up; cite the arXiv id with the ISMIR comment until it is.
- **What it tested.** Infilling of selected track-measures in a multi-track slice in REAPER; unmasked track-measures
  form the encoder prompt, and unselected items stay unchanged in the DAW (Fig. 2 caption, sec. 1, 4). New
  controls: horizontal and vertical onset density, pitch classes per onset, rhythmic interest, pitch step/leap
  propensity, an onset chromagram token, pitch-range tokens, and 1D/2D rhythmic conditioning (sec. 3-4). T5-like
  encoder-decoder, large model about 3.5x the parameters of CA1; trained on public-domain and permissively licensed
  MIDI, with Lakh folders used only for validation and test (sec. 4, 7). Objective: note F1, pitch-class histogram
  entropy difference and groove similarity on random, whole-track and last-bar infilling (sec. 5.1, Table 1). Control
  adherence per bin (sec. 5.2). Listening study: 18 snippets (6 real, 12 co-created), 28 volunteers, about 10.4
  snippets each, 0-4 ratings on four axes, paired t-tests with Holm-Bonferroni (sec. 5.3, Table 2).
- **Results relevant.** Note F1 77.01 / 70.74 / 78.34 for the large model vs 52.59 / 31.65 / 53.74 for CA1 (Table 1),
  with the caveat that CA2 received control information CA1 could not use. Controls are followed imperfectly (medium
  rhythmic interest hit 42% vs 35.2% unconditioned). No significant real vs co-created difference after correction; the
  author suspects low power. Key sentence: "We see a dramatic increase in performance of our models relative to CA"
  (sec. 5.1).
- **Limitations.** Imperfect control understanding; bins learned loosely; subjective results depend on the composer;
  style range limited by the training data. Unselected material is kept by the host workflow; no count of preserved
  notes is reported, and the author notes the model occasionally fails to follow prompted rhythms (sec. 5.1).
- **Narrowing.** Confirms the D2 statement. The native baseline B (lock-and-replace with the rest held fixed) is the
  standard infilling setting, and C's context (neighbouring bars, other tracks) is what infilling models already
  condition on implicitly. What remains for D2 is narrower than "context-aware regeneration": an explicit, declared
  context (adjacent notes, motif, other roles' onsets) passed to one native rule generator, contrasted with the same
  generator without it, under exact locks whose preservation is counted by an oracle. No D1 narrowing.

### 3.5 MIDI-GPT (Pasquier et al.)

- **Identity.** Philippe Pasquier, Jeff Ens, Nathan Fradet, Paul Triana, Davide Rizzotti, Jean-Baptiste Rolland,
  Maryam Safi. "MIDI-GPT: A Controllable Generative Model for Computer-Assisted Multitrack Music Composition".
  Proceedings of the AAAI Conference on Artificial Intelligence 39(2), AAAI-25, doi:10.1609/aaai.v39i2.32138. Read as
  arXiv:2501.17011v2 (4 Feb 2025; v1 28 Jan 2025; comment "AAAI 25"); arXiv non-exclusive licence. Access A; the AAAI
  OJS page refused automated access on 2026-12-09, so the AAAI pages and any differences from v2 are unchecked.
- **What it tested.** Track-level infilling (add n tracks given k) and bar-level infilling (regenerate selected bars
  given past, current and future context) with a track-concatenated event representation (sec. 2.2, 3). Controls:
  instrument, style, note density (10 levels), polyphony and duration ranges, and a hard polyphony limit by masked
  sampling (sec. 4, 7.3). GPT-2-style model, about 20M parameters, 2048-token window, trained on GigaMIDI (sec. 5).
  Experiments: training-set duplication by piano-roll Hamming distance (100 trials) and Jaccard originality (250 trials
  per bar count), StyleRank similarity (100 trials, binomial test), and control accuracy (100 trials) (sec. 7). No user
  study of its own; it cites the MMM-C study (sec. 7 intro).
- **Results relevant.** Infilled material is judged stylistically equivalent to originals at temperature 1.0; density
  control is mostly exact; polyphony control is weaker than duration control (sec. 7.2-7.3). Exact duplication rates
  are in figures only. Key sentence: "MIDI-GPT is able to consistently avoid duplicating the musical material it was
  trained on" (abstract), which the body qualifies to infills of 4 or more bars.
- **Limitations.** Dataset bias and unclear legal status (ethics statement); 8-16 bar context; heuristic
  originality search; weak polyphony control. The paper does not state that non-selected bars are copied exactly; they
  are context, and the fill is generated after them.
- **Narrowing.** Confirms the D2 statement with Composer's Assistant 2: held-fixed context and attribute-controlled
  infilling are not new. It has no contrast of the same generator with and without declared context, and no
  preservation count, so the remaining D2 contrast stands. No D1 narrowing.

### 3.6 At Equal Inference Cost (Dylan et al.)

- **Identity.** David Dylan, Aoife Brennan, Cian Murphy, Niamh O'Sullivan, Conor Kelly, Saoirse Walsh (Trinity
  College Dublin, University College Dublin, Dublin City University). "At Equal Inference Cost, Multi-Agent Structure
  Does Not Beat a Single Frozen Agent". arXiv:2609.04217v1, only version, cs.MA, CC BY 4.0. Access A (HTML v1).
- **Date check (prep item).** The abstract page and the HTML header both give v1 as submitted 25 Jun 2026, but an
  arXiv id beginning 2609 is assigned in September 2026. The paper gives no venue or other date. Its latest cited arXiv
  id is 2603.04900 and it cites no 2026 work after March, which fits a mid-2026 text but does not explain the id. It
  also refers to unpublished companion manuscripts that it does not cite. **The mismatch is not resolved from open
  sources.** Record it in the register row and treat the identity as unverified.
- **What it tested.** One frozen Qwen2.5-7B for every role, greedy decoding (sec. III, V). A Planner-Executor-Critic
  team whose three role prompts are evolved by coordinate ascent (MA-Evolve) vs an evolved single agent, at an equal
  number of LLM calls during evolution (iso-call budget), with an environment-rollouts regime as a best case for the
  team (sec. IV-V). ALFWorld, 134 held-out tasks; WebShop, 80 sessions. One greedy evaluation per cell, no seeds;
  task-level bootstrap CIs; McNemar (ALFWorld) and paired bootstrap (WebShop) (sec. VI, App. C).
- **Results relevant.** ALFWorld team 0.769 vs single 0.754, McNemar 9-7, p = 0.80, at 32.2 vs 18.0 evaluation calls
  per task; the gain over the stock agent comes from the executor. WebShop team 0.185 vs single 0.245 (p = 0.12).
  Key sentence: "Structure does not pay its own inference freight" (sec. VIII).
- **Limitations (sec. IX).** One 7B backbone, one topology, one optimiser, two benchmarks, single greedy runs; some
  leave-one-in cells unfinished after a planner-path error (sec. VII-B).
- **Narrowing.** Yes for any role-decomposition claim at matched budget (D1 only if W is the multi-role `aisong`
  route): adds one more null result to arXiv:2604.02460 and arXiv:2601.12307 in the register. Not relevant to D2. Given
  the unresolved identity, P06 should cite it only as supplementary, with the date caveat, and lean on the register
  works for the matched-budget point.

### 3.7 MMM-C usability study (Bougueng Tchemeube et al.)

- **Identity.** Renaud Bougueng Tchemeube, Jeffrey Ens, Cale Plut, Philippe Pasquier, Maryam Safi, Yvan Grabit,
  Jean-Baptiste Rolland. "Evaluating Human-AI Interaction via Usability, User Experience and Acceptance Measures for
  MMM-C: A Creative AI System for Music Composition". Proceedings of IJCAI-23, AI and Arts track, pp. 5769-5778,
  doi:10.24963/ijcai.2023/640. Access P (IJCAI proceedings page, HTML extraction of the version of record).
- **What it tested.** MMM in Cubase with one control (temperature, default 50%): the user selects bars on a track and
  clicks Generate; undo is available (sec. 4.2). Three tasks on 16-bar material (arrangement, variation, original
  composition) (sec. 4.3). Recruited from the vendor's beta-tester pool, June-July 2022, about 20-30 h per person over
  4-5 weeks (sec. 5). 34 onboarded, 18 completed at least one task (8 hobbyist, 10 professional) (sec. 6, 6.1).
  Instruments: SUS, an adapted CSI (13 of 18), two custom controllability items, TAM, and coded open questions (sec.
  4.4).
- **Results relevant.** SUS 71-76 across tasks; ease of control 5.23/10 and desire for more control 9.54/10; coded
  themes include difficulty steering (9/18) and repeated regeneration to find usable output (sec. 6). No significant
  hobbyist vs professional difference. Participant P1: "it was hard to feel in control of the result" (sec. 6).
- **Limitations.** No limitations section; 18 completers, 17 of them male; adapted CSI and unvalidated custom items;
  some tests unnamed; vendor co-authors and vendor recruitment. Whether material outside the selected bars is locked
  is not stated.
- **Narrowing.** Weakly, and only for D2 option (3): user judgements of selection-and-regenerate tools exist, and
  they report low perceived control. It is a usability study, not a blinded keep/edit preference of outputs, and it
  has no preservation measure. No D1 narrowing.

## 4. SeraEdit re-read (sections 3.1-3.2) and what it means for D1

Source: register row `doi:10.1016/j.softx.2026.103158` (SoftwareX 36:103158), read as the author's R1 manuscript in
the register cache (section 1). SeraEdit is already in the register (C07, C08); no new row is drafted.

- **Task source.** 120 development tasks over 20 short CC0 synthetic scores written for the repository, spanning
  transposition, rhythm, harmony/key, voice/texture, dynamics, insertion/deletion, ties/slurs, meter, compound edits
  and expected refusal; each task carries target and protected scope and deterministic constraints (sec. 3). 110 are
  executable, 10 are expected refusals, with separate denominators (sec. 3.1). Task review was done by one
  pseudonymous reviewer, twice, so there is no inter-rater measure (sec. 3). Two six-task pilots overlapped the core
  set and led to a documentation change before freezing; the author states this is not held-out generalisation
  (sec. 3.1).
- **Budget.** One DeepSeek API alias with no immutable snapshot, run once per task and condition on 2 Oct 2026;
  temperature 0, thinking off, 8,192-token output limit, no cache or transport retries; at most two model repairs, for
  Sera Full only. The author: "this is a system comparison, not an equal-call-budget comparison" (sec. 3.1).
  Estimated main-run cost USD 1.03 (not a receipt). 43 repair responses.
- **Refusal rule.** Strict success needs the task constraints, valid MusicXML, complete non-target preservation, a
  produced score and no refusal. Sera Full refuses when the eight checks still fail after bounded repair; refusal on an
  executable task counts as an erroneous refusal, refusal on an expected-refusal task as a correct one. Leakage is any
  measured non-target change among produced scores. Results: Full Rewrite 72/110 strict, 17/105 leaking, 5 erroneous
  refusals; Patch Only 65/110, 18/92, 10; Sera Full 63/110, 0/73, 34; all three 10/10 correct refusals. Paired
  bootstrap over 20 score clusters: Sera Full minus Full Rewrite strict success -8.18 pp, 95% CI [-21.10, 5.50].
  Replaying Sera Full without repair: 62/120 correct outcomes vs 73/120 with repair, but 25 repaired editing tasks still
  ended in erroneous refusal.
- **Section 3.2.** Nine planted mutation families x 20 sources (180 invalid) plus 20 valid controls; all 180 rejected
  after fixing an ignored postcondition found by the same study (0/20 to 20/20 on those cases); 3/20 valid controls
  rejected by an export round-trip limitation. The author calls this regression evidence, not an estimate of real-model
  error rates.
- **Consequences for D1.**
  1. The matched provider budget in the D1 statement remains open: SeraEdit says outright that its arms are not
     budget-matched.
  2. Fresh, sealed briefs remain open: SeraEdit's tasks are author-written development tasks that overlap its pilots.
  3. D1 should report **wrong refusal** as a secondary: refusals on executable briefs over all executable briefs, with
     expected-refusal briefs (if any) on a separate denominator, following SeraEdit's split. It is SeraEdit's main cost,
     and S's refusal-on-locked-material rule invites the same trade-off.
  4. D1 should report preservation both among produced outputs (SeraEdit's leakage denominator) and over all briefs
     with no output counted as a failure for E, so that refusal cannot buy preservation unseen.
  5. D1's "at most 1 repair" matches SeraEdit's repair-on/off replay; a no-repair replay of S's first responses would
     be a cheap, offline secondary and mirrors SeraEdit's 62 vs 73 result.

## 5. Changes proposed to the R08 novelty prep (for the P06 author; not applied here)

- 3.1/3.5 MuseCPEval: "audio-domain preservation metrics; 500 planted pairs; 11 valid listeners", not "validated
  preservation metric family" without qualifier.
- 3.1 and section 5 Q2, Not that Groove: "symbolic unit tests of request constraints, checked against one drummer on
  31 development items (TPR 89%, TNR 94%)"; it does not test preservation.
- 3.3 At Equal Inference Cost: date-id mismatch confirmed and unresolved; mark identity unverified.
- Section 5 D2: the remaining contrast is explicit declared context to one native generator vs the same generator
  without it, under exact locks with oracle-counted preservation. Implicit context conditioning is standard (CA2,
  MIDI-GPT).
- Section 5 D1: unchanged; the re-read supports the matched-budget and fresh-brief gaps; add wrong refusal as a
  secondary (section 4 item 3).

## 6. Draft register rows

Fields as in `docs/lab/paper/sources.csv`. `openalex` is left empty for the integrate tool to resolve; the rows are
not cached (no PDF fetched), so cache fields are empty with `missing,not-cached`. `used_in` is empty until a claim or
P06 links them. Round 2 is assumed.

```csv
arxiv:2610.36715,Cervera2026smebench,Matthieu Cervera; Francesco Paissan; Micael Antunes; Mirco Ravanelli; Ricard Marxer; Cem Subakan,SMEBENCH: Benchmarking Neural Music Editing with Synthetized MIDI Edits,2026,"arXiv preprint 2610.36715v1 (no venue comment; full text read as arXiv HTML v1, 2026-12-09)",preprint,10.48550/arXiv.2610.36715,2610.36715,,https://arxiv.org/abs/2610.36715,https://arxiv.org/pdf/2610.36715v1,arxiv,,full_text,,,,missing,not-cached,2,False,
```

```csv
arxiv:2512.14629,Vishe2026evaluating,Yash Vishe; Eric Xue; Xunyi Jiang; Zachary Novack; Junda Wu; Julian McAuley; Xin Xu,Evaluating Music Context Preservation: A Multi-facet Framework for Music Editing Systems,2026,"arXiv preprint 2512.14629v2 (arXiv comment: Accepted by ISMIR 2026; proceedings DOI not yet resolved; full text read as arXiv HTML v2, 2026-12-09)",preprint,10.48550/arXiv.2512.14629,2512.14629,,https://arxiv.org/abs/2512.14629,https://arxiv.org/pdf/2512.14629v2,arxiv,cc-by,full_text,,,,missing,not-cached,2,False,
```

```csv
arxiv:2505.08203,Zhang2026not,Li Zhang,Not that Groove: Zero-Shot Symbolic Music Editing,2026,"arXiv preprint 2505.08203v2 (v1 2025-05-13; v2 2026-05-05 read as arXiv HTML; no venue comment)",preprint,10.48550/arXiv.2505.08203,2505.08203,,https://arxiv.org/abs/2505.08203,https://arxiv.org/pdf/2505.08203v2,arxiv,cc-by-sa,full_text,,,,missing,not-cached,2,False,
```

```csv
arxiv:2407.14700,Malandro2024composers,Martin E. Malandro,Composer's Assistant 2: Interactive Multi-Track MIDI Infilling with Fine-Grained User Control,2024,"arXiv preprint 2407.14700v1 (arXiv comment: to be published in ISMIR 2024; proceedings DOI not yet resolved; full text read as arXiv HTML v1, 2026-12-09)",preprint,10.48550/arXiv.2407.14700,2407.14700,,https://arxiv.org/abs/2407.14700,https://arxiv.org/pdf/2407.14700v1,arxiv,cc-by,full_text,,,,missing,not-cached,2,False,
```

```csv
doi:10.1609/aaai.v39i2.32138,Pasquier2025midigpt,Philippe Pasquier; Jeff Ens; Nathan Fradet; Paul Triana; Davide Rizzotti; Jean-Baptiste Rolland; Maryam Safi,MIDI-GPT: A Controllable Generative Model for Computer-Assisted Multitrack Music Composition,2025,"Proceedings of the AAAI Conference on Artificial Intelligence 39(2) (AAAI-25); read as arXiv 2501.17011v2 (arXiv comment: AAAI 25), locators are v2 sections; AAAI page refused automated access 2026-12-09",conference,10.1609/aaai.v39i2.32138,2501.17011,,https://doi.org/10.1609/aaai.v39i2.32138,https://arxiv.org/pdf/2501.17011v2,arxiv,,full_text,,,,missing,not-cached,2,False,
```

```csv
arxiv:2609.04217,Dylan2026at,David Dylan; Aoife Brennan; Cian Murphy; Niamh O'Sullivan; Conor Kelly; Saoirse Walsh,"At Equal Inference Cost, Multi-Agent Structure Does Not Beat a Single Frozen Agent",2026,"arXiv preprint 2609.04217v1 (no venue comment; IDENTITY FLAG: v1 stamped 2026-06-25 but the 2609 id implies September 2026, unresolved 2026-12-09; full text read as arXiv HTML v1)",preprint,10.48550/arXiv.2609.04217,2609.04217,,https://arxiv.org/abs/2609.04217,https://arxiv.org/pdf/2609.04217v1,arxiv,cc-by,full_text,,,,missing,not-cached,2,False,
```

```csv
doi:10.24963/ijcai.2023/640,Tchemeube2023evaluating,Renaud Bougueng Tchemeube; Jeffrey Ens; Cale Plut; Philippe Pasquier; Maryam Safi; Yvan Grabit; Jean-Baptiste Rolland,"Evaluating Human-AI Interaction via Usability, User Experience and Acceptance Measures for MMM-C: A Creative AI System for Music Composition",2023,"Proceedings of IJCAI-23, AI and Arts track, pp. 5769-5778 (read as the IJCAI proceedings HTML, 2026-12-09)",conference,10.24963/ijcai.2023/640,,,https://www.ijcai.org/proceedings/2023/640,,none,,full_text,,,,missing,not-cached,2,False,
```

