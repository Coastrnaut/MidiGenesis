# RP-177 opportunities, theme C: evaluation, metrics, listening-free validity and statistics

Tree read: 8bd65cb9 (research/paper worktree, 2026-12-04)
RP-176 reread files read: none present (docs/lab/paper/archive/reread-audit/ held only manifest.json at read time and at write time)
Literature queries: arXiv API; all:IDyOM; 2026-12-04; 3 hits, 1 kept (arxiv:2607.25787)
Literature queries: arXiv API; all:"musical expectation" AND all:surprisal; 2026-12-04; 4 hits, 0 new kept (duplicate of the above)
Literature queries: arXiv API; all:"anytime-valid" AND all:"e-values"; 2026-12-04; 39 hits, 0 kept (applied papers; the tutorial below kept instead)
Literature queries: arXiv API; all:"always valid" AND all:"A/B"; 2026-12-04; 13 hits, 1 kept (arxiv:1512.04922)
Literature queries: arXiv API; ti:"safe anytime-valid inference"; 2026-12-04; 1 hit, 1 kept (arxiv:2210.01948)
Open PDFs saved (gitignored): C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2607.25787.pdf, arxiv-1512.04922.pdf, arxiv-2210.01948.pdf
Corpus and red-team PDFs read (cached, hash-verified via docs/lab/paper/archive/reread-audit/manifest.json or docs/lab/pdf): arXiv 2010.07518, 2209.00182,
2103.03098, 2606.20536, 2610.34477, 2510.20270, 1511.01844, 1306.1461, 2509.13658, 2610.03589 (red-team C13), 2511.07268 (red-team C13);
yang-lerch2020.pdf, raffel2014.pdf (mir_eval), 2003.08505.pdf (Musgrave et al.), yin2022-originality-report.pdf.
Dedup: keyword search of name/scope/acceptance/files of all 184 features in docs/lab/round6/ledger-proposal.json (surprisal, entropy,
information content, compress, sequential, e-value, anytime, optional stopping, self-similar, boundary, segmentation, held-out, gaming,
exploit, originality, kernel, overlap, inter-set, drift, leak, fold, calibration.cpp, compare, inconclusive, fitness) plus the matching
round6-plan.md and experiments-r6.md entries; best matches read in full.

## C-01 Per-song expectancy profile from a short-term variable-order model

- Theme: C
- Novelty: the experiment backlog has no surprisal or predictability measure (0 hits for surprisal, information content, PPM, Markov in the 184
  features); nearest are R6-012 (exact-recurrence ceiling), R6-016 (development detector) and R6-223 (trivial-generator controls), which
  count repetition but not how predictable each note is in context. In the literature IDyOM-style information content is an analysis
  tool for listeners and corpora; using a song-only short-term model as a listening-free guard inside an AI composition loop (MCP and
  studio, next to the existing metric vector) was not found in the read works.
- Sources:
  - arxiv:2209.00182 | Sec. 3.1.3 (song-specific foreground model beats background), Sec. 3.3 and Fig. 7 right, Sec. 4.1.3 (Music Transformer below 1 bit for the last 30% of songs) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2209.00182.pdf | counted | "repetition is not random but follows a plan in which novelty is revealed"
  - arxiv:2607.25787 | Sec. 2 (LTM vs STM, PPM over orders, IC and entropy, Eq. 1); Sec. 1 (querying predictions while a sequence is built) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2607.25787.pdf | open | "short-term model (STM), updated as the current sequence unfolds"
- Code gap: `src/analysis/analysis.cpp:354` (8bd65cb9) - melody.pitch_entropy is an order-0, position-free histogram entropy; `absent: grep -rniE "surpris|information content|ppm|variable.order|cross.entropy" src/analysis src/evolution include/midigenesis/analysis` (no hit)
- Change: add an expectancy family in mg_core (`src/analysis/metric_expectancy.cpp`): a count-based variable-order model (PPM with a
  fixed escape method, orders 0..5) over the melody line's pitch, interval and inter-onset viewpoints, fitted online on the analysed song
  only (no corpus, no stored model, no training step), returning per-note information content and entropy. Registry metrics (neutral
  descriptors, not preferences): `expectancy.ic_mean`, `expectancy.late_low_ic_share` (share of notes in the last 30% with IC < 1 bit,
  the Sec. 4.1.3 over-predictability signal) and `expectancy.boundary_ic_rise` (mean IC of the first notes after section starts minus
  mid-section mean); the per-note curve goes into the evaluation view and `studio analyze` JSON, and the metrics into `evaluate.metrics`.
- Acceptance test: offline ctest on constructed fixtures: (1) a 12-note hand-built melody matches per-note IC from an independent
  stdlib Python PPM in the test within 1e-9; (2) a constant repeated-pitch line gives `ic_mean` < 0.5 bit and uniformly random pitches
  over 48 semitones give `ic_mean` > 4 bits (R6-223's trivial generators can be reused once present); (3) a planted paste-loop transform
  (first 8 bars copied to fill the song) raises `late_low_ic_share` by >= 0.3 over the source song on each of 6 fixtures; (4) rerun is
  byte-identical; `governance.qt_free_core` still passes.
- Size: L (parts: (a) PPM model, per-note IC/entropy and the oracle test, <= 3 h; (b) registry metrics, metric cards, evaluation-view
  curve and studio/MCP exposure, <= 2 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-012, R6-016, R6-223, R6-149 -> new (none computes predictive information content; R6-223 supplies controls only)
- Constraints: C1 ok (count-based statistics of the analysed song itself, like the existing entropy metrics; no neural model, no corpus,
  no training); C2 ok (no provider); C3 ok (pure C++ in mg_core, no Qt or network); C4 ok (offline); C5 ok (no reference music); C6 ok
  (fixture tests only)
- Risks: the long-term (corpus) half of IDyOM is deliberately absent, so the measure is song-relative only; thresholds such as 1 bit come
  from one pop corpus (POP909) and must stay advisory; readers may treat low IC as "bad" although repetition is a style choice.

## C-02 Phrase and section structure by minimum description length, scored against the plan

- Theme: C
- Novelty: the experiment backlog segments realised notes only inside one experiment (R6-053, E02's research script `segment_notes.py`, reporting
  segment count and order); no product analyzer returns a labelled hierarchical structure (phrases with repeat letters, sections, new vs
  repeated material over time) or scores plan-vs-detected agreement with standard segmentation measures. Dai et al. extract such
  structures for corpus analysis; turning them into a plan-adherence check for an LLM planning loop is new in the read literature.
- Sources:
  - arxiv:2010.07518 | Sec. 3.1 (structure string, Eq. 1 SDL), Sec. 3.3 (pair matching, cliques, search; 92% of human labels), Sec. 4.2 (sections from separators) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2010.07518.pdf | counted | "we model structural description as a form of data compression"
  - arxiv:2209.00182 | Sec. 3.3 (more than half of phrases repeat immediately; 79% of songs have 15-35% new material; Fig. 7 left) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2209.00182.pdf | counted
  - url:colinraffel.com/publications/ismir2014mir_eval.pdf | Sec. 3.4 (boundary P/R/F within a window, pairwise label P/R/F, normalized conditional entropy) | C:/GIT/MidiGenesis/docs/lab/pdf/raffel2014.pdf | counted
- Code gap: `src/analysis/metric_form.cpp:116` (8bd65cb9) - form metrics reduce the bar self-similarity matrix to scalars (repeated-block coverage, boundary novelty) and return no phrase labels or sections; `src/analysis/structure_adherence.cpp:1` - sections are matched by order against the declared sections, never against a structure detected from the notes
- Change: add `analysis::detectStructure` in mg_core: from the existing transposition-normalized bar similarity (formSelfSimilarityMatrix)
  find matching phrase pairs of 2..16 bars, merge them into phrase sets, choose the labelling with the smallest structure description
  length (Dai et al. Eq. 1, h and g as documented defaults) by dynamic programming plus bounded search, and infer sections from
  non-repeating separators. Output: a structure string (for example `i4A8B8A8B8o2`), a per-decile new-vs-repeated material profile and,
  when the plan declares sections, agreement scores (boundary F at +-1 bar, pairwise label F, over/under-segmentation entropy, defined as
  in mir_eval Sec. 3.4 and reimplemented). Exposed read-only through `studio analyze --structure` and the existing score.sections MCP
  output (a `detected` block beside the declared one).
- Acceptance test: offline ctest with 50 seeded constructed songs per planted form (AABA with 8-bar phrases; verse-chorus ABAB C B; a
  through-composed song with no repeats): the detected string equals the planted labelling up to letter renaming in >= 45 of 50 for each
  repeating form; boundary F (+-1 bar) = 1.0 on exact planted repeats; the through-composed songs show no repeated letter in >= 45 of
  50; the pairwise label F implementation matches an independent stdlib reference on 20 random labelings within 1e-12; outputs
  byte-identical on rerun.
- Size: L (parts: (a) phrase-pair search, SDL selection and sections, <= 3 h; (b) agreement scores, decile profile, studio/MCP exposure
  and tests, <= 3 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-053, R6-014, R6-016, R6-019 -> new (R6-053 counts segments in one experiment script; R6-014 measures seams at
  declared boundaries; neither labels repeated phrases nor scores plan-vs-detected agreement in the product)
- Constraints: C1 ok (search over repetitions, no learned model); C2 ok; C3 ok (mg_core, no Qt or network); C4 ok; C5 ok (no reference
  songs; published corpus figures are cited, not copied as targets); C6 ok
- Risks: SDL weights were hand-tuned on Chinese pop; songs without a clear melody line need the non-melodic labels; the agreement score
  can be gamed by planning trivial forms (pair with C-05); worst-case search time must be capped and reported.

## C-03 Set-versus-set comparison that states its sample size and what it can detect

- Theme: C
- Novelty: the product compares two pieces (evaluate.compare) and measures within-batch duplicates and reference coverage
  (diversity.h), but has no set-level distribution comparison; the experiment backlog has none either (0 hits for kernel, overlap area, inter-set,
  two-sample). The kernel-metric paper shows that a distribution distance must report its sample budget and the changes it detects at
  that budget; a comparison command that computes its own detection profile on planted changes at the user's n was not found as a tool
  in the read literature.
- Sources:
  - doi:10.1007/s00521-018-3849-7 | Sec. 3.4.1-3.4.3 (intra-set and inter-set distances, Gaussian KDE with Scott's rule, KLD and overlapped area) | C:/GIT/MidiGenesis/docs/lab/pdf/yang-lerch2020.pdf | counted
  - arxiv:2610.34477 | Abstract; Sec. 1 (at 780 samples per side default kernels rarely detect rotations, always detect mean shifts) | C:/GIT/MidiGenesis/docs/lab/pdf/2610.34477.pdf | counted | "a reported kernel distance state its sample budget"
  - arxiv:2511.07268 | Sec. 3.1 and Table 1 (KLD and OA ranked model checkpoints as listener ratings did) | C:/GIT/MidiGenesis/docs/lab/pdf/2511.07268.pdf | red-team | "FMD, KLD, and OA closely align with human judgments in ranking model quality"
- Code gap: `include/midigenesis/analysis/diversity.h:99` (8bd65cb9) - analyzeBatchDiversity reports duplicates, nearest-neighbour distances and coverage for one batch; `absent: grep -rniE "inter.?set|two.?sample|permutation test" src/analysis include/midigenesis/analysis` (only a comment in diversity.cpp:3)
- Change: add `analysis::compareSets(A, B, features)` in mg_core and `studio compare-sets` (JSON): per registered symbolic metric, the
  Yang-Lerch intra/inter-set distance densities with overlap area and KLD; one permutation two-sample test (energy distance on
  standardized metric vectors, fixed seed, 9,999 permutations); and a sensitivity profile computed at the given n by planting three
  changes into resamples of A (0.5 SD mean shift on one metric, 50% contraction toward the mean as a diversity collapse, half the items
  duplicated) and reporting the detection rate over 100 seeded replicates. The output always names n per side and both set
  identities. Intended uses: engine-version regression on fixed briefs and seeds, album songs vs independent songs, and recorded
  provider arms.
- Acceptance test: offline ctest: (1) two independent seed batches of one engine over the same 24 briefs: permutation p >= 0.05 in >= 93
  of 100 seeded splits (type I near nominal); (2) the planted 50% contraction is detected in >= 80 of 100 replicates at n = 24; (3) OA of
  a set with itself is 1 within 1e-9; (4) the JSON schema test fails when n or the sensitivity profile is missing; (5) byte-identical
  rerun.
- Size: L (parts: (a) OA/KLD and the permutation test in mg_core with tests, <= 3 h; (b) sensitivity profile and studio command, <= 3 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-005, R6-050, R6-102, R6-104 -> new (R6-005 reports metrics per song with seed variance; R6-050 estimates ICC;
  R6-102 and R6-104 compare pairs or album arms with their own measures; none tests two sets' distributions or reports detection power)
- Constraints: C1 ok (registry metrics, no neural embedding such as CLaMP); C2 ok; C3 ok; C4 ok; C5 ok (sets are the project's own
  outputs or declared fixtures); C6 ok
- Risks: the red-team result is about system ranking, not single pieces, so the command must never label a single song; small n gives low
  power, which the profile makes visible rather than fixes; metric redundancy (E44) inflates the vector dimension.

## C-04 Anytime-valid paired A/B tests so optional model arms can stop early within budget

- Theme: C
- Novelty: every experiment entry uses `Stopping rule: Fixed n` (experiments-r6.md) and the product's prompt A/B protocol stops only on
  budget or failures; looking at a fixed-n p-value after each paid pair inflates false positives, while an e-process stays valid at any
  stopping time. The experiment backlog has no sequential method (0 hits for sequential, e-value, optional stopping). E-processes are standard in
  statistics and web A/B platforms but were not found in the read music-generation or LLM-evaluation works.
- Sources:
  - arxiv:1512.04922 | Abstract; Sec. 1 and Fig. 1 (A/A test crosses the 95% line under continuous monitoring) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-1512.04922.pdf | open | "wholly unreliable if users endogenously choose samples sizes by continuously monitoring"
  - arxiv:2210.01948 | Abstract; Sec. 2.5-2.6 (Ville's inequality, sequential tests from e-processes) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2210.01948.pdf | open | "remain valid at all stopping times"
- Code gap: `include/midigenesis/analysis/paired_stats.h:31` (8bd65cb9) - only fixed-n tests (Wilcoxon signed-rank, Holm, bootstrap); `specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md:65` - the A/B stop rule is a budget stop (80% of the cap), not an evidence stop
- Change: add a paired sign e-process (betting on per-brief win/loss with a fixed grid mixture of bets) and a confidence sequence for the
  win probability to the one statistics package (R6-002's package; a mirror in paired_stats only if a product caller needs it); let a
  protocol or runner entry declare `Stopping rule: e-process (reject at E >= 1/alpha; stop for futility at the budget cap)`, used only by
  optional paid or live-local arms; fixed-n confirmatory entries are unchanged.
- Acceptance test: offline seeded simulation in ctest: (1) under p(win) = 0.5 with a look after every pair up to n = 200, rejection rate
  <= 0.05 plus Monte Carlo error over 10,000 runs; (2) control: re-applying the fixed-n exact sign test after every pair rejects > 0.10
  (shows the inflation the method removes); (3) under p(win) = 0.75 the median stopping n is <= the fixed-n sign test's n for 80% power
  from the R6-121 calculator or closed form; (4) deterministic output.
- Size: M (parts: e-process, confidence sequence and simulation tests in one unit, <= 3 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-121, R6-122, R6-126, R6-127, R6-092 -> new (power, TOST, deviation report and library validation are fixed-n;
  R6-092 stops the autonomous loop on quality and budget, not on statistical evidence)
- Constraints: C1 ok; C2 ok (model arms stay optional and go through the existing consent and budget path); C3 ok (statistics only); C4 ok
  (tests are offline simulations); C5 ok; C6 ok (no paid run needed to pass)
- Risks: e-processes have lower power than a fixed-n test at the planned n; Holm across families needs e-value-aware handling (keep
  sequential arms outside confirmatory families or use e-value multiplicity rules); bet grid must be frozen before data.

## C-05 Held-out audit metrics withheld from every optimising loop, with a gap report

- Theme: C
- Novelty: today every registered metric is visible to any caller of evaluate.metrics and to the campaign composite, so the metrics that
  judge a loop are the ones it can optimise. The comparative benchmark already keeps primaries out of its fitness (precedent) but the
  product loops do not. The experiment backlog measures exploitation in one experiment (R6-051, E10) and audits tool schemas (R6-113) but no feature
  partitions metrics into optimisable and audit sets or reports the gap after each optimising run. Hidden tests are known in LLM coding
  benchmarks; applying them to music metrics in an AI composition loop was not found in the read music works.
- Sources:
  - arxiv:2510.20270 | Sec. 5 and Fig. 7 (hidden tests vs full access vs read-only) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2510.20270.pdf | counted | "Hiding tests from agents reduces cheating success rate to near zero"
  - arxiv:2610.03589 | Abstract; Sec. 5.1 (single-evaluator preference optimisation on MusicGen-small) | C:/GIT/MidiGenesis/docs/lab/pdf/2610.03589.pdf | red-team | "the targeted evaluator improves while other independent evaluators deteriorate"
  - doi:10.1007/s00521-018-3849-7 | Sec. 2.2.2, p. 4 (danger of custom metrics) | C:/GIT/MidiGenesis/docs/lab/pdf/yang-lerch2020.pdf | counted | "evaluating with a metric that is part of the system design"
  - arxiv:1511.01844 | Abstract; Sec. 3 (criteria largely independent) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-1511.01844.pdf | counted
- Code gap: `src/mcp/evaluation_tools.cpp:270` (8bd65cb9) - evaluate.metrics returns every computeSymbolicMetrics value to any caller, role subsets included; `src/evolution/campaign.cpp:160` - campaigns optimise the composite over computeMetrics; precedent: `src/evolution/comparative_benchmark.cpp:704` keeps primaries out of the fitness
- Change: add an `exposure` field (`optimisable` / `audit`) to the R6-006 MetricCard and freeze an audit set by a seeded draw (at least
  one metric per family, none in the default composite weights or benchmark fitness), recorded with its hash. Loop-facing surfaces (role
  tool subsets of evaluate.metrics and evaluate.compare, critique prompt metric summaries, campaign and refine fitness, autonomous loop
  objectives) omit audit metrics and return `mcp.evaluate.withheld` with a count when asked by id; user-facing studio analyze and the
  GUI show everything. Every optimising run appends a gap report: change of the optimised objective vs the share of audit metrics that
  moved outside their seed-noise band in either direction.
- Acceptance test: offline ctest: (1) a governance census over every role subset and loop objective finds 0 audit ids reachable;
  (2) a scripted mock provider requesting an audit id gets `mcp.evaluate.withheld`, not `unknown_metric`; (3) `studio analyze` still lists
  as many metrics as the registry; (4) a campaign over 24 fixtures writes a gap report with all fields present and byte-identical on
  rerun; (5) the frozen audit set hash matches the recorded one.
- Size: L (parts: (a) card field, frozen audit set, MCP and role filtering, <= 3 h; (b) gap report in campaign, refine and autonomous
  loop, <= 3 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-051, R6-012, R6-113, R6-006, R6-010 -> new (E10 measures exploitation once, R6-012 caps recurrence, R6-113 audits
  schemas and capability classes, R6-006 adds the card without exposure rules)
- Constraints: C1 ok; C2 ok (applies equally to Claude, Qwen and mock); C3 ok (filtering lives in mcp/orchestration; mg_core only gains
  a card field); C4 ok; C5 ok; C6 ok
- Risks: ImpossibleBench reports that hiding tests also lowered legitimate performance, so withholding may weaken useful critique;
  correlated metrics leak the audit signal (check against E44 clusters); a small audit set gives a noisy gap.

## C-06 Split-leakage audit: held-out calibration pieces are transposed copies of calibration pieces

- Theme: C
- Novelty: a concrete finding in the current code plus a general check. In syntheticCalibrationSet the held-out split is `v % 4 == 3`;
  the electronic builder depends only on v mod 3, v mod 2 and the tonic, so held-out v = 3, 7, 11 share every rule input except the
  tonic with calibration v = 9, 1, 5; pop_rock held-out v = 11 shares progression, rhythm and tempo with v = 2 (tonic and one kick
  differ). The held-out coverage check therefore partly re-measures the calibration pieces. The experiment backlog freezes folds and seals a holdout
  (R6-020, R6-105, R6-245) but never checks splits for cross-split near-duplicates (0 hits for leak, calibration.cpp).
- Sources:
  - arxiv:1306.1461 | Sec. 2.3 (exact, recording, artist and version repetitions); Sec. 4.2 (artist filtering lowers reported accuracy) | C:/GIT/MidiGenesis/docs/lab/pdf/repro-sturm-gtzan-1306.1461.pdf | counted | "repetitions, mislabelings, and distortions"
  - doi:10.1007/978-3-030-58595-2_41 | Sec. 2.3 (training with test set feedback) | C:/GIT/MidiGenesis/docs/lab/pdf/2003.08505.pdf | counted | "Training with test set feedback leads to overfitting on the test set"
- Code gap: `src/analysis/calibration.cpp:210` (8bd65cb9) - split by `v % 4 == 3`; `src/analysis/calibration.cpp:128` and `:142` - electronic varies only by v % 3, v % 2 and tonic; `src/analysis/calibration.cpp:99` and `:103` - pop_rock progression, tempo and rhythm from v % 3 and (v / 3) % 3; `src/analysis/calibration.cpp:312` - held-out coverage computed on these pieces
- Change: (1) add a split-leakage check (mg_core function plus `studio splits check`): for any declared split (calibration bands, E04/E32
  folds, sealed holdout vs tuning prompts and fixture sets) report cross-split pairs by transposition-invariant similarity (diversity
  fingerprints, R6-219 representations once present) and by shared generator rule inputs; a freeze refuses a split with an undeclared
  pair above threshold. (2) Regroup the calibration split so all pieces sharing rule inputs land on one side, and report held-out
  coverage before and after.
- Acceptance test: offline ctest: (1) on the current set the check reports >= 3 electronic cross-split pairs with transposition-invariant
  similarity >= 0.95 (if it reports fewer, the finding is refuted and recorded as such); (2) after regrouping, 0 cross-split pairs >= 0.8;
  (3) a planted transposed fixture copy across two folds fails the governance test; (4) held-out coverage is printed for both splits and
  the change is recorded; (5) deterministic.
- Size: L (parts: (a) check, calibration regroup and tests, <= 3 h; (b) wiring into the fold and holdout freeze steps, <= 2 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-020, R6-105, R6-245, R6-049, R6-004 -> new (folds are frozen by seed and the holdout is authored blind, but no
  feature tests the splits for near-duplicate leakage; R6-049 changes bands' sources, not the split)
- Constraints: C1 ok; C2 ok; C3 ok (mg_core, no Qt or network); C4 ok; C5 ok (only the project's own synthetic pieces); C6 ok
- Risks: Builder::near octave folding may change a few intervals, so similarity may be just below 1.0 (threshold set at 0.95);
  regrouping shrinks the held-out set and may lower reported coverage, which must be reported, not tuned away.

## C-07 Noise-aware compare: dominance only beyond the engine's own seed noise

- Theme: C
- Novelty: evaluate.compare decides `a_dominates` / `b_dominates` from one realisation of each version, so a reseed of the same plan can
  "win". The experiment backlog measures seed variance in an experiment (R6-050, E09) and adds equivalence testing for registered experiments (R6-122)
  but leaves the product compare unchanged. Probability-of-outperforming with intervals and "inconclusive below measured noise" are
  recommended for ML benchmarks; applying them inside an AI composition tool's compare was not found in the read music works.
- Sources:
  - arxiv:2103.03098 | Sec. 4.1 (criteria to conclude: P(A > B) with percentile bootstrap, significant and meaningful); Sec. 4.2 (error rates of the criteria) | C:/GIT/MidiGenesis/docs/lab/pdf/2103.03098.pdf | counted | "statistically significant and meaningful"
  - arxiv:2606.20536 | Abstract (protocol); Sec. 4.1 (between-seed vs within-seed spread, CoV about 1.3%) | C:/GIT/MidiGenesis/docs/lab/pdf/2606.20536.pdf | counted | "treat any FID gap below the empirically measured"
- Code gap: `src/mcp/evaluation_tools.cpp:474` (8bd65cb9) - compare computes one metric vector per version and the relation from raw deltas, with no noise floor
- Change: add optional `reseed: k` to evaluate.compare and `studio compare` (default 0 keeps today's output, now labelled `single
  realisation`): realise each version's plan k times with distinct engine seeds (plan replay, R6-009), report per metric P(A > B) over the
  k x k pairs with a percentile bootstrap interval, label rows `indistinguishable` when the interval contains 0.5, and compute dominance
  only on objectives whose interval excludes 0.5.
- Acceptance test: offline ctest: (1) two versions realised from the same plan with different seeds, k = 8: >= 95% of rows
  `indistinguishable` and relation `none` or `equal`; (2) a planted plan change (doubled note density) makes the density metric
  distinguishable with the interval excluding 0.5; (3) k = 0 output equals today's except the added label (golden test); (4) byte-identical
  rerun.
- Size: L (parts: (a) P(A > B) and bootstrap interval in mg_core with tests, <= 2 h; (b) reseed path through plan replay and the MCP and
  studio outputs, <= 3 h)
- Placement: feature backlog proposal
- Dedup: inspected R6-050, R6-122, R6-009, R6-010 -> new (E09 estimates variance offline, TOST is for experiments, plan replay and
  rankers do not label compare rows)
- Constraints: C1 ok; C2 ok; C3 ok (engine reseeds offline); C4 ok; C5 ok; C6 ok
- Risks: candidates without a stored plan cannot be reseeded (report `not_reseedable`); k realisations cost time on long songs (cap k and
  report it); dominance becomes rarer, which agents must handle.

## C-08 Baseline-calibrated originality report and a polyphonic piano-roll representation

- Theme: C
- Novelty: small; mostly new evidence for planned work. The near-literal screen uses a fixed 0.35 threshold (R6-008) and E04 calibrates
  detector thresholds on planted labels (R6-020); R6-219 adds interval, contour and onset representations. New here: derive the
  threshold from a baseline distribution of originality scores within the reference set itself and plot originality over time in the
  output (Yin et al.), and add a piano-roll similarity that searches shifts, transpositions and duration ratios for polyphonic copies
  (SSIMuse).
- Sources:
  - doi:10.1007/s42979-022-01220-y | Use cases 1-2 and Eq. 1 (originality score OS = 1 - max similarity; baseline from the corpus; originality as a function of time) | C:/GIT/MidiGenesis/docs/lab/pdf/yin2022-originality-report.pdf | counted
  - arxiv:2509.13658 | Abstract; Sec. 1-2 (binary piano roll, search over shifts, transpositions and duration ratios; no model training) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2509.13658.pdf | counted
- Code gap: `src/analysis/analysis.cpp:641` (8bd65cb9) - the screen flags at a fixed threshold on maximum n-gram overlap, with no baseline distribution and no time profile
- Change: hand to R6-219/R6-020 as added evidence: a within-reference baseline (leave-one-out originality scores) reported beside every
  screen result, an originality-over-time curve, and an optional piano-roll representation for polyphonic tracks.
- Acceptance test: offline: on R6-018 planted copies the piano-roll representation reaches similarity 1.0 for exact and time-scaled
  polyphonic copies; the baseline percentile of each screened song is printed; byte-identical rerun.
- Size: M (parts: piano-roll representation and baseline percentile, <= 3 h)
- Placement: strengthens R6-219
- Dedup: inspected R6-008, R6-020, R6-219, R6-102 -> strengthens R6-219 (same detector library and representation slot; threshold
  calibration already in R6-020)
- Constraints: C1 ok (SSIMuse needs no training); C2 ok; C3 ok; C4 ok; C5 ok (references are the project's own or declared originals); C6 ok
- Risks: a baseline from a small project reference set is unstable; similarity never decides legal questions (keep the disclaimer).

## Rejected candidates

| Title | Source | Failed check | Note |
|---|---|---|---|
| Frechet Music Distance or kernel distances on CLaMP embeddings as a set metric | arxiv:2412.07948 (read); arxiv:2610.34477 | C1 | needs a pretrained neural music embedding model; C-03 keeps the idea with registry features only |
| Learned per-sample music quality score as a guard | arxiv:2603.22677 (red-team register entry, PDF not opened) | C1 | learned neural quality model; also not read, so not a source |
| Originality as a function of training epoch | doi:10.1007/s42979-022-01220-y | C1 | requires training a model; the baseline/time-profile parts moved to C-08 |
| Metamorphic testing of generators, analyzers and metrics | arxiv:2209.00182 (motivation only) | duplicate | R6-136..R6-140 and R6-143 already plan relations, harness and census |
| Brief-paraphrase robustness of the parser | none beyond the experiment backlog | duplicate | R6-141, R6-142, R6-144 |
| Power and MDE calculator, TOST, multiverse | arxiv:2103.03098 | duplicate | R6-121, R6-122, R6-125 |
| Published POP909 structure statistics (50-90% repeated coverage, 15-35% new material) as hard style bands | arxiv:2010.07518, arxiv:2209.00182 | duplicate | R6-049 freezes the band source list; adding sources would change a frozen feature; C-02 reports the figures as advisory only |
| LLM-based monitor for metric gaming transcripts | arxiv:2510.20270 Sec. 6 | C6 | the monitor needs a paid model arm to function as the primary check; C-05 keeps an offline guard instead |
| Known-groups construct validity of metrics | doi:10.1007/s00521-018-3849-7 | duplicate | R6-145, R6-146, R6-148 |
