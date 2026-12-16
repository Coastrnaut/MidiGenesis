# Round 2 research and implementation evidence plan

Snapshot: 6de8bf2f4e02b6348db4dfc4ac038e554c20a8cb; initial research 2026-11-30. Sources R01–R15 and R18–R20 were surfaced through web research; R16–R17 are official documentation starting points to verify at implementation. This is a literature triage, not a completed full-text systematic review. No code or data copied. Claude must retrieve original full texts where available, identify exact sections, distinguish hypotheses from evidence, and expand the register to 40+ reviewed sources. Store PDFs only in a local ignored cache where permitted, record URL/hash/date and never commit restricted copies. No external music models or copyrighted corpus needed.

**MG-140 status (2026-11-30):** the verified register now lives in [source-register.md](../../../../tools/repo_check/data/research/source-register.md)
(human-readable) and [sources.jsonl](../../../../tools/repo_check/data/research/register/sources.jsonl) (machine-readable, one line per source; checked by `mg_repo_check research-register`
and CTest `governance.research_register`). It holds 86 sources verified by live retrieval, maps all 165 active
features MG-137..MG-301 to sources or explicit rationales, and records
excluded candidates. `sources.json` supersedes the `round2-sources.json` name proposed in the method section
below. Survey rows R01-R09, R13-R18 were re-verified there (R01=S044, R02=S032, R03=S033, R04=S030, R05/R06=S031,
R07=S007, R08=S011, R09=S028, R13=S062, R14=S068, R15=S072, R16=S075, R17=S065/S066, R18=S029); R10-R12, R19 and R20 were not re-verified and are listed as excluded.
The table below is preserved unchanged as the initial triage.

| ID | Source | URL | Engineering implication |
|---|---|---|---|
| R01 | Herremans, Chuan & Chew, A Functional Taxonomy of Music Generation Systems (2017) | https://arxiv.org/abs/1812.04186 | Taxonomy by musical function; motivates separate melody/harmony/arrangement engines. |
| R02 | Yang & Lerch, On the evaluation of generative models in music (2020) | https://doi.org/10.1007/s00521-018-3849-7 | Compare descriptor distributions, not a universal quality score. |
| R03 | Lerch et al., Survey on the Evaluation of Generative Models in Music (2025) | https://doi.org/10.1145/3769106 | Human listening, usability and multiple evaluation dimensions. |
| R04 | MusPy metrics documentation | https://muspy.readthedocs.io/en/latest/metrics.html | Pitch/rhythm/polyphony/empty-beat descriptors and independent reference checks. |
| R05 | McKay & Cumming, jSymbolic 2.2 (2018) | https://zenodo.org/records/1492421 | Broad symbolic descriptor taxonomy; independently implement selected metrics. |
| R06 | jSymbolic feature explanations | https://jmir.sourceforge.net/manuals/jSymbolic_manual/featureexplanations_files/featureexplanations.html | Candidate definitions and edge cases; no code copying. |
| R07 | Lerdahl & Krumhansl, Modeling Tonal Tension (2007) | https://doi.org/10.1525/mp.2007.24.4.329 | Tension and resolution as contextual targets, not guarantees of emotion. |
| R08 | Herremans & Chew, MorpheuS research | https://www.dorienherremans.com/morpheus/ | Recurrence and tension profiles as research inspiration; independently implement and review claims/licensing before adopting specific techniques. |
| R09 | Foote, Automatic audio segmentation using a measure of audio novelty (2000) | https://doi.org/10.1109/ICME.2000.869637 | Self-similarity and novelty; adapt symbolic bar descriptors with bounds. |
| R10 | Recent advances in music generation: methods, evaluation, and challenges (2026) | https://doi.org/10.1007/s10462-026-11582-x | Controllability and evaluation limitations; no training plan. |
| R11 | Constraining Generative Models: A Survey from the Constraint Programming Perspective (2026) | https://ijcai.org/proceedings/2026/864 | Constrained sampling and search; screen specific methods before use. |
| R12 | Pachet research notes | https://www.francoispachet.fr/fr/notes/ | Variable-order Markov generation with global constraints; use original fixtures and bounded independent algorithms. |
| R13 | Algorithmic Composition Using Narrative Structure and Tension (2025) | https://doi.org/10.24963/ijcai.2025/1116 | Research lead for narrative/energy trajectories and leitmotifs. |
| R14 | Anthropic structured outputs | https://platform.claude.com/docs/en/build-with-claude/structured-outputs | JSON schema output and strict tool use; validate actual model/API support. |
| R15 | Anthropic data retention | https://platform.claude.com/docs/en/manage-claude/api-and-data-retention | Disclose provider data flow and verify current terms; no blanket privacy guarantee. |
| R16 | MCP protocol documentation | https://modelcontextprotocol.io/specification/ | Pin compatible protocol version and stdio transport; verify client support. |
| R17 | Anthropic Messages API reference | https://platform.claude.com/docs/en/api/messages | Verify request, response, tool blocks, streaming, usage, version headers. |
| R18 | FMP novelty segmentation tutorial | https://www.audiolabs-erlangen.de/resources/MIR/FMP/C4/C4S4_NoveltySegmentation.html | Understand self-similarity matrices and boundary detection, adapt to original symbolic descriptors. |
| R19 | Briot, Hadjeres & Pachet, Deep Learning Techniques for Music Generation | https://doi.org/10.1007/978-3-319-70163-9 | Taxonomy and representation background only; specialized model training excluded. |
| R20 | Empirical Study on How People Perceive AI-generated Music | https://doi.org/10.1145/3511808.3557235 | Subjective evaluation design lead; do not equate numerical metrics with listener satisfaction. |

## Research method

For each strategy and metric: search primary literature (Google Scholar, Crossref, publisher/author sites), summarize in own words, check license and use original code, record contrary findings and alternatives, propose algorithm with mathematical formula/pseudocode, complexity, bounded inputs, target role, failure cases, independent oracle, fixtures and ablation. Distinguish direct implementation of a documented classic from a new independently designed variant. Do not use a copyrighted corpus or download models. For recent literature, verify claims and whether a license applies before implementation; if uncertain use simpler classical alternatives or block the feature. Claude web research may run in development only, not silently from the app. Use a research matrix in docs/lab/engineering/research/round2-sources.json with source_id, title, author, year, url, retrieved date, evidence excerpt or paraphrase, page/section, methodology, limitation, claims addressed, strategy/metric IDs, license and reviewer. Require independent critic and verification before promotion.

## Research hypotheses and tests
- Constraint-aware phrase generation can improve coherent cadences and preserve user locks compared with unconstrained note sampling (R01,R11,R12). Test same motif/seed/length; compare validity, cost, preference.
- A recurring theme and section-level targets can improve perceived long-form coherence (R07,R08,R13). Compare fixed eight-bar repetitions, varied motifs, shuffled sections and tension-guided arrangements; no claim of superiority without listening.
- Self-similarity matrices and localized novelty can diagnose form and transitions (R09,R18); compare AABA, shuffled, repetitive and deliberate ambient fixtures, cap O(B²) work.
- Descriptor distributions and multiobjective ranking are diagnostic, not universal beauty measures (R02–R06,R10). Use target ranges, uncertainty, avoid rewarding redundant metrics or pathological extremes.
- Human preference, usability and cost are separate from validity (R03,R20); randomized blinded same-instrument audio, consent, paired comparison, inter-rater reliability and confidence intervals. No fabricated human feedback.
- Claude can use schema-constrained planning and strict tools (R14), but syntactically valid outputs still require semantic checks. Compare direct MGL vs tool-guided vs critique vs offline baseline, matched budget and prompts; local Qwen optionally.
- No specialized neural music model, weight training, tokenizer expansion, distillation, or copied outputs in this design.

## Metric implementation contract
Existing 39 metrics are baseline; inventory IDs in src/analysis/analysis.cpp. Each new metric must carry version, mathematical definition, raw units, normalized mapping (if appropriate), target range not universally maximize, scope (note/phrase/section/track/song/batch), missing-data rule, confidence, source, analytic fixtures, property tests and complexity. For histogram comparisons use normalized distributions with Jensen-Shannon divergence, state binning/smoothing; for entropy H=-sum p log2 p (unknown on no events); for self-similarity cosine or bounded distance on standardized bar features (zero vector treated explicitly), diagonal excluded in recurrence; use transposition-invariant interval sequence for motifs; tension curves report proxy, not emotion. Hard validation and lock invariance never traded for score. Calibrate on original/approved fixtures; preserve raw vector and report coverage. At least 100 unique metric IDs total, do not count aliases. See expanded ledger for specific families and acceptance tests.

## Strategy implementation contract
Start with existing 118 strategy registry entries and exact fixture hashes. New entries have stable ID, version, input role, timing/range/seed/parameter schema, explanation, source, independent implementation, min/max parameter tests, multi-seed/meter/key/range invariants and output fingerprint. Distinct hashes alone do not establish semantic novelty. A strategy family can share primitives, not simply rename or re-seed a generator. At least 250 total distinct strategies, 50 genre profiles, 100 arrangement templates, 50 transformations and 50 mutation operators, with quality review. Maintain legacy deterministic fixtures and introduce changed behavior via explicit versioned presets or migration. Research and test before counting.

## Initial strategy and metric feature map
- **MG-222 Constrained melody search:** Implement bounded dynamic programming, forward-checking, bidirectional phrase completion, cadence-targeted search, exact-endpoint search, interval-budget search and rhythm-conditioned search. Gate: Seven distinct strategies with feasibility oracle, impossible constraints and seed tests.
- **MG-223 Motivic transformation library:** Implement interval expansion/contraction, pitch rotation, rhythmic rotation, fragmentation, recombination, interpolation, displacement, augmentation/diminution variants and metric reinterpretation. Gate: Ten useful transforms with semantic identities and lock-aware fixtures.
- **MG-224 Phrase architecture:** Implement sentence form, period with contrasting consequent, compound period, rounded phrase, sequence-to-cadence, antecedent expansion, elision and phrase truncation. Gate: Eight distinguishable phrase structures with phrase-length and cadence tests.
- **MG-225 Melodic expectation:** Implement bounded implication-realization-inspired candidates, leap compensation, phrase arch with focal note, controlled surprise and repetition avoidance using original rules. Gate: Five independently reviewed variants, not replication of proprietary engines.
- **MG-226 Voice-leading optimization:** Implement shortest-path chord voicing, assignment-based voice motion, common-tone retention, contrary outer voices, register-aware voicing and spacing targets. Gate: Six strategies with brute-force small oracle and explicit infeasibility.
- **MG-227 Harmonic progressions:** Implement circle-of-fifths, descending thirds, ascending fifths, pedal-point reharmonization, modal interchange, secondary-dominant chain, deceptive cadence and chromatic approach. Gate: Eight distinct harmonization strategies with harmonic map tests.
- **MG-228 Tonal motion:** Implement pivot modulation, common-tone modulation, direct modulation, sequential modulation, tonicization and return-to-tonic plan. Gate: Six strategies, explicit key segments and cadence boundaries.
- **MG-229 Counterpoint expansion:** Implement second-species, third-species, fourth-species suspension, florid, invertible two-part, contrary-motion and rhythmic imitation. Gate: Seven strategies with style-dependent rules, playable range and independence.
- **MG-230 Canonic and fugal forms:** Implement delayed canon, interval canon, diminution canon, augmentation canon, stretto and subject/countersubject exposition. Gate: Six distinct forms with interval/time relationship oracles.
- **MG-231 Rhythm grammar:** Implement additive groupings, metric displacement, complementary rhythms, hocket, hemiola, cross-rhythm and alternating density. Gate: Seven strategies with exact rational pulse and accent fixtures.
- **MG-232 Groove algorithms:** Implement accent redistribution, correlated timing deviations, laid-back bass, push-pull ensemble, swing ratio curve and ghost-note variation. Gate: Six distinct approaches; zero amount identity and bounded timing.
- **MG-233 Percussion composition:** Implement call-response drum phrases, orchestrated tom fills, brush-inspired accents, breakbeat variation, ostinato development and phrase-boundary fills. Gate: Six distinct strategies and correct GM note mapping.
- **MG-234 Bass interaction:** Implement contrary-to-lead bass, syncopated anticipations, chromatic approach walking, delayed-root bass, pedal-to-walking transition and call-response bass. Gate: Six strategies with chord/pulse constraints.
- **MG-235 Accompaniment textures:** Implement stride, ragtime-style alternating accompaniment, waltz, ostinato development, broken chord contrary motion and sparse comping response. Gate: Six genre-neutral or idiomatic strategies, no copied repertoire.
- **MG-236 Arpeggio extensions:** Implement pendulum with skipped endpoints, alternating inversion, rhythmic masking, register exchange, interleaved chord sets and phase-shifted arpeggiation. Gate: Six distinct strategies with order/duration tests.
- **MG-237 Integer sequence research:** Implement prime-gap, Golomb, van der Corput, Beatty, Stern-Brocot and Rudin-Shapiro mappings within musical constraints. Gate: Six bounded strategies with known reference sequences.
- **MG-238 Dynamical systems research:** Implement Rössler, Thomas, Ikeda, tent, circle and standard-map musical mappings. Gate: Six finite bounded deterministic strategies, independent numeric references.
- **MG-239 Reaction-diffusion and automata:** Implement Gray-Scott-inspired rhythm mapping, excitable media, reversible elementary automata, cyclic automata and coupled cell rhythms. Gate: Five strategies with bounded grids and reference steps.
- **MG-240 Graph-based composition:** Implement scale-degree graph walk, chord-transition graph, shortest-path motif connection, Eulerian phrase traversal and spanning-tree thematic form. Gate: Five strategies with graph oracle and disconnected failure.
- **MG-241 Stochastic phrase design:** Implement constrained first-order sampling with backward feasibility, renewal processes, correlated random walk, weighted grammar and duration-conditioned sampling. Gate: Five strategies using original fixtures, no learned commercial corpus.
- **MG-242 Spectral and acoustic mappings:** Implement harmonic partial ranking, inharmonic partial mapping, modal vibration contours, interference rhythms and beat-frequency accents. Gate: Five strategies with controlled pitch quantization.
- **MG-243 Minimalism and phase:** Implement additive process, subtractive process, gradual phase shift, rhythmic permutation and register accumulation. Gate: Five distinctive transformations with bounded phase cycles.
- **MG-244 Algorithmic form:** Implement rondo, variation set, arch form, sonata-inspired exposition/development/recapitulation, passacaglia and ground bass development. Gate: Six form strategies, theme return and exact duration.
- **MG-245 Narrative energy planning:** Implement piecewise tension/energy targets, density staging, delayed climax, multiple climaxes and controlled release. Gate: Five arrangement strategies with target curve comparisons.
- **MG-246 Orchestration textures:** Implement register partition, timbral handoff, octave doubling, antiphonal sections, sparse-to-dense layering and melody foregrounding. Gate: Six strategies with range, density and role tests.
- **MG-247 Instrument idioms:** Implement piano hand allocation, string section divisi, guitar-friendly voicing, wind breath rests and brass call-response. Gate: Five strategies with practical constraints and exceptions.
- **MG-248 Expression generation:** Implement phrase crescendo, cadence ritardando, articulation contrast, accent shaping, rubato compensation and coordinated ensemble timing. Gate: Six strategies preserving note lifecycle and global duration.
- **MG-249 Transition generation:** Implement harmonic pivot bridge, rhythmic thinning, motif pickup, drum fill, dropout, register sweep and energy ramp. Gate: Seven strategies respecting exact transition window.
- **MG-250 Genre profiles:** Add at least 40 meaningful additional profiles including electronic, acoustic, jazz, classical, ambient and experimental styles. Gate: 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning.
- **MG-251 Arrangement template catalog:** Add at least 100 meaningful form templates covering 1–20 minute songs and multiple meters. Gate: All compile, duration validated, no duplicate aliases.
- **MG-252 Catalog integration:** Register and document all new strategies with stable IDs, parameter schemas, provenance, fixtures and opt-in defaults. Gate: At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump.
- **MG-253 Multi-seed semantic diversity:** Evaluate each new strategy across multiple keys/meters/ranges/seeds and compare semantics, not merely different hashes. Gate: Coverage matrix and alias audit; unstable strategies disabled with reason.
- **MG-254 Advanced generator composition:** Allow pipelines of motif, harmony, rhythm, arrangement and expression transformations with typed compatibility. Gate: Pipeline order, provenance and bounded failure tests.
- **MG-255 Generator discovery lab:** Claude-assisted research -> independent implementation -> tests -> candidate batch -> review -> promotion with explicit isolation. Gate: At least five documented successful research cycles; no unchecked executable code.
- **MG-256 Generator UX:** Expose new strategies, parameter controls, search, preview, role filtering and pinned seeds in GUI and CLI. Gate: Native Qt interaction and headless tests for selection and export.
- **MG-257 Metric baseline audit:** Inventory 39 existing metrics with formulas, polarity, units, confidence and overlap; distinguish raw descriptors from preference scores. Gate: No silent metric renaming; baseline report and versioned schema.
- **MG-258 Pitch statistics:** Add pitch range, pitch-class entropy, pitch-class transition entropy, unique pitch count, repeated-pitch ratio and register histogram distance if absent. Gate: Analytic fixtures, transposition tests and unknown handling.
- **MG-259 Interval descriptors:** Add interval entropy, mean absolute interval, leap ratio, direction reversals, repeated interval n-gram and leap recovery. Gate: Exact toy melody oracles; monophonic policy documented.
- **MG-260 Harmonic descriptors:** Add chord-tone weighted duration, accented nonchord resolution, harmonic rhythm variance, common-tone retention, chord progression entropy and cadence coverage where novel. Gate: Synthetic harmony comparisons and intentional dissonance settings.
- **MG-261 Voice-leading descriptors:** Add assignment cost, outer-voice contrary motion, voice crossing, spacing, unresolved tendency tones and parallel interval rate. Gate: Brute-force voicing oracle and style-aware interpretation.
- **MG-262 Tonal tension descriptors:** Research independently implement pitch-class dispersion, tonal centroid motion, distance to key, tension curve correlation and resolution lag; evaluate legal status before reproducing specific algorithms. Gate: Known examples, no perception guarantee, source attribution.
- **MG-263 Rhythmic descriptors:** Add onset entropy, inter-onset histogram, duration entropy, syncopation estimate, onset-pattern similarity and metric accent alignment. Gate: Known rhythm fixtures across meters and swing.
- **MG-264 Cross-track groove descriptors:** Add kick-bass alignment, complementary onset coverage, accent agreement, onset collision density and intertrack timing deviation. Gate: Synthetic multitrack tests; genre-conditioned targets.
- **MG-265 Texture descriptors:** Add polyphony mean/variance, empty beat rate, sustained overlap, register occupancy, active track count variance and density arc. Gate: Empty/monophonic/polyphonic fixtures; no assumption higher better.
- **MG-266 Form and recurrence metrics:** Add transposition-normalized self-similarity matrix, repeated block coverage, section contrast, motif recurrence, boundary novelty and phrase-length distribution. Gate: Known AABA vs shuffled examples; quadratic work capped.
- **MG-267 Development metrics:** Add motif edit distance, transformation diversity, thematic return timing, melodic novelty ratio and repetition balance. Gate: Known transforms and original/shuffled controls.
- **MG-268 Expressive descriptors:** Add velocity contour correlation, dynamic range, articulation ratio, tempo deviation, phrase-end timing and accent consistency. Gate: Known dynamics fixtures and meaningful missing-data handling.
- **MG-269 Audio preview descriptors:** Add RMS, crest factor, silence fraction, transient density, peak/clipping and spectral centroid using same instrument renders. Gate: Analytic PCM fixtures; distinguish timbre from composition.
- **MG-270 Originality and diversity:** Add transposition/tempo-invariant fingerprint matching, within-batch duplicate rates, nearest-neighbor distances and coverage. Gate: Original synthetic overlap fixtures, no legal conclusion.
- **MG-271 Prompt and structure adherence:** Extend typed constraint evaluation to section energy, duration, role, motif return, key shifts and explicit exclusions. Gate: Mismatch report identifies exact region and hard/soft category.
- **MG-272 Metric localization:** Return bar/track/phrase slices, supporting note IDs, confidence and diagnostic suggestions. Gate: Localized fixture identifies planted defect without global mutation.
- **MG-273 Metric calibration:** Use original/admissible reference music, genre-specific target distributions and sensitivity sweeps. Gate: Held-out calibration, no maximize-everything objective; confidence reported. **Implemented (MG-273):** original synthetic reference pieces (3 styles x 12, labelled; no corpus, no human ratings), split before fitting (variant % 4 == 3 held-out), Hyndman-Fan definition-7 quantile bands (S110, bibliographic record), confidence <= 0.3 at 9 pieces, held-out coverage reported, two-sided fit; claims, limitations and provenance in [source-register.md](../../../../tools/repo_check/data/research/source-register.md) and [Metric calibration](../../reference/metrics/README.md#metric-calibration-mg-273-mgcalibrationv1).
- **MG-274 Multiobjective ranking:** Implement Pareto front, diversity archive, normalized metrics and preference-aware scoring. Gate: Synthetic dominance oracle and unknown metric handling. **Implemented (MG-274):** Pareto fronts by repeated non-dominated sorting with crowding distance (Deb et al. 2002, S111, bibliographic record), unknown objectives incomparable by default (pessimistic policy explicit), preference score only inside a front, RMS-distance diversity archive; brute-force oracle 240 synthetic candidates x 2 policies, 0 mismatches. Bradley-Terry (S039) not used: no human paired comparisons exist. See [Multiobjective ranking](../../reference/metrics/README.md#multiobjective-ranking-mg-274-mgrankingv1).
- **MG-275 Metric catalog target:** Register at least 100 distinct meaningful metrics total after dedup, with formula, bounds, direction, confidence, source and tests. Gate: Count unique IDs and coverage; metric estimates not claims of quality.
- **MG-276 Evaluation visualization:** Add self-similarity heatmap, tension/energy curves, per-track metric breakdown and candidate differences. Gate: Qt model and rendered plot tests; export JSON/CSV.
- **MG-277 Mutation catalog:** 66 named operators (motif 19, rhythm 15, harmony 11, arrangement 7, expression 14) next to the 6 frozen round-1 operators; exact postconditions; lock, seed and invariant tests. See `docs/lab/reference/evolution/mutation-catalog.md`.
- **MG-278 Crossover catalog:** section, phrase, rhythm, harmonic and motif crossover with key/track/bar alignment, repair and note-level provenance; 500-child validity property test.
- **MG-279 Diversity search:** novelty archive, quality-diversity grid and deterministic crowding as opt-in research candidates; exact toy oracle and diversity report.
- **MG-280 Local refinement:** region-restricted hill climbing, bounded beam, simulated annealing and Pareto acceptance over the mutation catalog; known-objective tests and preservation audit.
- **MG-281 Critic-guided evolution:** strict versioned critique schema (offline, mock or model source) converted to localized MG-277 operators with typed rejections; offline critic from MG-272 localization; guided vs uniform random mutation on equal proposal budgets with separate real-provider section (not run: no owner-enabled model critique). Informed by S049 and S050 (fitness design in evolutionary music) and S063 (metric gains are not musical value). Reference fixture: guided mean improvement above random but random wins 5 of 8 seeds; no quality claim.
- **MG-282 Campaign improvements:** staged campaigns (evolve, offline critique, critic-guided refine, finalize) with per-job budgets, hash-chained checkpoint lineage, artifact verification on resume and finalist export; interrupted-and-resumed runs reproduce the uninterrupted baseline byte for byte. MG-129 campaigns unchanged. Register S049/S050 (long evolutionary sessions); checkpoint design is original engineering.
- **MG-283 Preference modeling:** local store of pairwise choices with provenance (user / synthetic), genre ratings, L2-regularized Bradley-Terry ranking (S039, bibliographic record) with approximate standard errors, explicit sufficiency and data labels, reset and local export marked `"upload": "never"`. Synthetic fixtures only: closed-form two-item oracle and known-order recovery (Kendall tau 1.0 on 8 items). No human preference data exist; none is claimed. See [Local preference modeling](../../reference/metrics/README.md#local-preference-modeling-mg-283).
- **MG-284 Blind listening protocol:** tooling for owner-run studies following preregistration v1: same offline renderer and instrument set, exact trim with fade, RMS loudness matching with a peak ceiling (stated as RMS, not BS.1770), seeded blinding codes with a sealed key, per-rater randomized orders with no consecutive shared prompt (optional reverse pairs reported as a deviation), rating forms with the preregistered R1/R2 wording, validated import and long-format export labelled by provenance. No study run, no participants, human evidence pending. Register S037, S038, S034, S040. See [Blind listening protocol and tooling](../protocol/protocol.md#blind-listening-protocol-and-tooling-mg-284).
- **MG-285 Human evaluation study:** owner-blocked (no participants, no ratings). Ready-to-run package in [the protocol page](../protocol/protocol.md#human-evaluation-study-package-mg-285): information sheet, consent line in every form, instructions, preregistered R1/R2 plus exploratory melody, groove, emotion, arrangement and overall scales and five usability items (original wording); draft preregistration v2 adds the rater-combination rule (mean, median sensitivity), exact tied signed-rank p, the 12-cell Holm family with not-run cells at p = 1, pair-resampling percentile bootstrap and a simulated sample-size justification (8 raters minimum). Analysis verified on synthetic data and a brute-force oracle only. New register entries S114 Wilcoxon (1945), S115 Efron (1979), S116 Kerby (2014), bibliographic records; Holm (1979) not registered (no verifiable record), procedure stated explicitly.
- **MG-286 Comparative benchmark:** offline arms A0..A3 of preregistration v1 on the 30 tuning prompts x 3 seeds (exploratory development data; holdout evaluation is an owner-run, hash-checked final-evaluation mode, not run), conformance outcomes O1..O5 only, equal critique budgets (24 proposals), evaluations, wall time, cost 0; local LLM, Claude direct MGL, Claude tools and A4 reported as blocked (no consent, credentials or budget; no call). Statistics reuse S114/S115/S116. Findings: the round-1 planner throws for presets with inline forms (36 failed cells recorded) and the MGL path yields no chord map, so O1/O2 are unknown for A1/A2. Metric differences only; no quality claim, no comparison with other products. See [Round-2 comparative benchmark on the tuning prompts](../metrics-studies/studies.md#round-2-comparative-benchmark-on-the-tuning-prompts-mg-286).
- **MG-287 Metric validity study:** metric-versus-human correlation (Spearman, S117; Kendall tau-b, S118; bootstrap S115; Holm across metrics) and inter-rater reliability (Krippendorff alpha, S040) implemented and verified on synthetic data and an independent oracle only; **blocked** until owner-run ratings exist. Validity evidence without listeners on the 36 MG-273 synthetic reference pieces with expectations stated before the run (construct-validity framing, S119): invariance under tempo and velocity, known groups against a seeded pitch shuffle (chord-tone ratio passes; phrase development, gap fill and leap recovery fail; energy arc fit unknown on this material), single-metric gaming (leap recovery and accent alignment gameable), and rank stability of the MG-286 tuning ranking (stable only for O3). No metric is promoted to a quality proxy (S042 decision). See [Metric validity study](../metrics-studies/studies.md#metric-validity-study-mg-287).
- **MG-290 Research iteration 1:** the MG-286/MG-287 findings become a checked research backlog (14 items with hypothesis, evidence, counterevidence, planned change, status and next experiment; `scripts/research_backlog.py`). In-scope fix: inline form lists resolve in `gen::formTemplate` (36 form-lookup failures -> 0); tuning benchmark and validity report re-run with before/after deltas (A1 vs A0 on O3 unchanged in direction; O3 ranking no longer stable, O4 now stable). Reported, not fixed: chord map on the MGL path (needs `src/ai` or `src/mgl`) and a newly exposed MGL refusal of `choir` on a chords track. New source S120 (von Hippel and Huron 2000) as a register-based competing explanation for gap fill and leap recovery. Tuning set only; no holdout, no human data. See [round2-iteration-1.md](round2-iteration-1.md).
- **MG-292 Provider studio UX:** one studio panel for mode (Offline default, Mock demo, Local server, Claude), consent state and revocation, masked credentials with manual Switch account (automatic failover only on 401/403), explicit status check, user-entered prices with a labelled worst-case output estimate and session budget (fail closed), and transcript retention (off by default) and sharing. Every Local/Claude action asks for consent first; process-wide transport counters in the single guarded transport and the host resolver show zero attempts at startup, idle and while editing. Sources S072 (data retention, restated in own words with the check date) and S074 (per-token pricing; no shipped prices); no new source was needed. Mock replies are labelled as not a real model; no real provider was contacted in validation.

## Evolution search literature pending register verification (MG-279, MG-280)

Cited from prior knowledge in an offline run. Bibliographic data was not re-checked online, so these are not yet
entries in `sources.json`. Verify them before registering. The implementations are independent; no code or text was
copied.

| Candidate | Locator | Used for | Limitation |
|---|---|---|---|
| Lehman & Stanley (2011), Abandoning objectives: evolution through the search for novelty alone, Evolutionary Computation 19(2) 189-223 | DOI 10.1162/EVCO_a_00025 | k-nearest-neighbour novelty, threshold archive (MG-279) | Non-musical domains; novelty depends on descriptors |
| Mouret & Clune (2015), Illuminating search spaces by mapping elites | arXiv:1504.04909 | Grid of elites over behaviour descriptors (MG-279) | Grid resolution and ranges are design choices |
| Mahfoud (1995), Niching methods for genetic algorithms, PhD thesis, UIUC (IlliGAL 95001) | thesis | Deterministic crowding (MG-279) | Mutation-only variant used here |
| Kirkpatrick, Gelatt & Vecchi (1983), Optimization by simulated annealing, Science 220(4598) 671-680 | DOI 10.1126/science.220.4598.671 | Annealing schedule (MG-280) | Heuristic cooling |
| Metropolis et al. (1953), Equation of state calculations by fast computing machines, J. Chem. Phys. 21(6) 1087-1092 | DOI 10.1063/1.1699114 | Acceptance criterion (MG-280) | Physics context |
| Russell & Norvig, Artificial Intelligence: A Modern Approach, 4th ed., Pearson | textbook | Hill climbing, local beam search (MG-280) | Textbook summary |
| Deb, Pratap, Agarwal & Meyarivan (2002), NSGA-II, IEEE TEC 6(2) 182-197 | DOI 10.1109/4235.996017 | Pareto dominance definition only (MG-280) | No NSGA-II machinery implemented |

## Genre profile evidence (MG-250)

Before: 10 MG-060 presets. After: 52 profiles (10 historical unchanged + 42 new: electronic 10, acoustic 6, jazz 7,
classical 7, ambient 4, experimental 6, popular 2), each composable by id with existing engines only
(`include/midigenesis/generators/genre_profiles.h`, user table in `docs/lab/reference/guides/engines.md`). Parameters are
generic, widely taught conventions; each profile records which existing register entries inform it (S001 species
counterpoint, S017 classical form, S020 syncopation/groove, S021 timelines, S048 chorale harmonisation, S049 jazz
tune forms, S052 stochastic composition, S053 L-systems, S054 cellular automata, S055 1/f noise, S058/S059 process
music) and labels everything else "general practice convention". No artist, composer, work or recording is named
or modelled; no stylistic authenticity or listening outcome is claimed. No new sources were fetched (offline run).
Distinctness: a 12-field categorical descriptor (family, metre, tempo band, groove@amount, grammar, key mode, bars
per chord, form signature, role set, drum, bass and melodic engines) must differ in at least 4 fields for every
pair involving a new profile (frozen historical pair classical~piano_solo differs in 3: documented exception);
`test_genre_profiles` recomputes it independently and reports the closest pairs. Profiles are a static,
explicitly selected parameter table.

## Arrangement template evidence (MG-251)

Before: 8 MG-060 form templates (label:bars only). After: 108 templates (8 historical unchanged + 100 new: song 16,
dance 18, jazz 12, classical 16, score 10, ambient 10, folk 8, experimental 10) in 11 metres (2/4, 3/4, 4/4, 5/4,
7/4, 6/8, 7/8, 9/8, 11/8, 12/8, 13/8), each with aliases, nominal tempo, a declared 1..20-minute window, and
sections with bars, energy and roles (`include/midigenesis/generators/arrangement_templates.h`, user table in
`docs/lab/reference/guides/engines.md`). Durations are computed (bars x metre / tempo) and must fall inside the
declared window; 31 first drafts failed that check and were corrected before implementation. Structural distance
(section-type edit distance, beat ratio, metre, energy curve) is at least 0.10 for every pair involving a new
template. Forms are generic, widely taught conventions informed by existing register entries (S017, S001, S048,
S049, S020, S021, S052, S053, S054, S055, S059, S062) or labelled "general practice convention"; no song-specific
structure is reproduced and no listening outcome is claimed. No new sources were fetched (offline run).

## Benchmark experiment
Freeze 10 genre prompts from round 1 and add stratified new prompts (short motifs, 32-bar forms, five-minute songs, odd meter, harmonic constraints, sparse ambience, dense groove, locked revision), split development/holdout by seed and prompt. A offline baseline, B expanded algorithmic, C local Qwen MGL, D Claude MGL direct, E Claude tool orchestration, F E + critic/evolution. Use fixed candidate budgets and matched playback, report prompt adherence, hard validity, metric distributions, novelty, listening preference, token/cost/latency and errors. Keep original source and separate real-model runs from mocks. No superiority claim until observed.

## Implementation-time source additions

Sources added to the verified register while implementing strategy features (register entries carry the full
claim, locator, limitation, provenance and decision; summary here). Verification on 2026-11-30 by Crossref API
bibliographic record only: claims are limited to title, venue and the standard attribution of the equations; no
article text was read; equations are mathematics and were implemented independently; nothing was copied.

- **MG-238 Dynamical systems research** (spec `specs/238-mg-238-dynamical-systems-research/research.md`):
  - S088 Rössler (1976), Phys. Lett. A 57(5):397-398 - the Rössler flow; parameters a = b = 0.2, c = 5.7 follow later common usage (not confirmed from the text).
  - S089 Thomas (1999), Int. J. Bifurcation and Chaos 9(10):1889-1905 - cyclically symmetric flow; b = 0.208186 is a commonly used chaotic value (not confirmed from the text).
  - S090 Ikeda (1979), Opt. Commun. 30(2):257-261 - origin of the ring-cavity map; S091 Hammel, Jones, Moloney (1985), JOSA B 2(4):552 - the planar map with parameter u (constants follow common secondary usage).
  - S092 May (1976), Nature 261:459-467 - background on one-dimensional maps only; the exact rational tent-map property is elementary and proved in the feature research notes.
  - S093 Jensen, Bak, Bohr (1983), PRL 50(21):1637-1639 - circle-map mode locking; MG-238 stays below critical coupling (K = 0.95).
  - S094 Chirikov (1979), Phys. Rep. 52(5):263-379 - the standard map.
  - Limitations: bibliographic verification only; chaotic orbits are deterministic per platform but not claimed bit-reproducible across compilers; no listening or perceptual claim.
- **MG-239 Reaction-diffusion and automata** (spec `specs/239-mg-239-reaction-diffusion-and-automata/research.md`):
  - S095 Gray and Scott (1984), Chem. Eng. Sci. 39(6):1087-1097 - the cubic autocatalysis kinetics behind the Gray-Scott reaction terms; MG-239 uses an integer fixed-point ring "inspired" by them (with reseeding), not a reproduction of published patterns (S057).
  - S096 Greenberg and Hastings (1978), SIAM J. Appl. Math. 34(3):515-523 - discrete excitable medium (resting, excited, refractory).
  - S097 Toffoli and Margolus (1990), Physica D 45:229-253 - invertible cellular automata; the second-order XOR construction is stated from standard usage.
  - S098 Bramson and Griffeath (1989), Ann. Probab. 17(1):26-45 and S099 Fisch, Gravner and Griffeath (1991), Stat. Comput. 1:23-39 - cyclic and excitable automata; MG-239 uses the deterministic threshold-1, range-1 ring variant and makes no flux/fixation claim.
  - S100 Mirollo and Strogatz (1990), SIAM J. Appl. Math. 50(6):1645-1662 - pulse-coupled oscillators; the synchronisation theorem (concave state function) is not claimed for MG-239's linear integer phases.
  - Limitations: bibliographic verification only; no listening or perceptual claim.
- **MG-240 Graph-based composition** (spec `specs/240-mg-240-graph-based-composition/research.md`):
  - S101 Euler (1741, presented 1736), Commentarii academiae scientiarum Petropolitanae 8:128-140 (Euler Archive E53, record-level verification) - Königsberg bridges; used as the not-Eulerian test fixture.
  - S102 Hierholzer and Wiener (1873), Math. Ann. 6:30-32 - constructive Eulerian circuits.
  - S103 Dijkstra (1959), Numer. Math. 1:269-271 - shortest paths; S104 Prim (1957), Bell Syst. Tech. J. 36(6):1389-1401 - spanning-tree growth; S105 Kruskal (1956), Proc. AMS 7(1):48-50 - independent MST oracle in tests.
  - The functional chord-transition table is an original summary written for MG-240; no source is claimed for it.
  - Limitations: bibliographic verification only; no listening or perceptual claim.
- **MG-241 Stochastic phrase design** (spec `specs/241-mg-241-stochastic-phrase-design/research.md`):
  - S106 Goldstein (1951), Q. J. Mech. Appl. Math. 4(2):129-156 - correlated (persistent) random walk.
  - S107 Smith (1958), J. R. Stat. Soc. B 20(2):243-284 - renewal theory (i.i.d. intervals).
  - S108 Booth and Thompson (1973), IEEE Trans. Computers C-22(5):442-450 - probabilistic grammars.
  - S109 Yu (2010), Artificial Intelligence 174(2):215-243 - explicit state durations (semi-Markov idea only; no hidden states, inference or learning).
  - Existing S045/S046 (Pachet, Roy et al.) are context only. All MG-241 weights and rules are original fixtures written for the feature; no corpus is used.
  - Limitations: bibliographic verification only; statistical checks use fixed seeds and 0.02 tolerances; no listening or perceptual claim.

## Feature notes: MG-288 musical regression library

- **Sources:** none new. `feature_map` records MG-288 as needing no external source (original fixtures). Contrast
  justifications reuse registered sources only where a convention is involved: parallel perfect intervals and part
  crossing (S002, Huron 2001), voice-leading distance (S014, Tymoczko 2006).
- **Material:** every case in `tests/support/regression_library.h` is original and hand-constructed (or produced by the
  project's own deterministic engines); no copied melodies, songs or corpora.

## Feature notes: MG-289 performance profiling

- **Sources:** none new. `feature_map` records MG-289 as needing no external source; warm-up plus repeated
  wall-clock timing with median reporting is used as plain engineering practice and no claim is attributed to the
  literature. Measurements cover only the recorded development machine (`docs/lab/engineering/benchmarks/perf-baseline-v1.json`).

## Feature notes: MG-298 cloud integration regression

- **Sources:** none new (the range from S160 stays unused); the regression oracles reuse registered, already verified
  sources: S066 (API base URL and versions), S069 (client tools: only offered tools are callable; strict schemas),
  S071 (401/403 key errors, 429 with `retry-after`, the spend-cap 429 without it, 529 overloaded, `request_id`),
  S076 (MCP least privilege and injection risks), S078 (LM Studio OpenAI-compatible endpoints on localhost), S083
  (SSRF: allowlists, no redirects, resolved-address checks) and S084 (RFC 9110 redirect semantics).
- **Real versus mock:** no provider was contacted for MG-298. The "actual authorized provider smoke" is the existing
  owner-authorized evidence of MG-128 (local Qwen, 2 records, 6 runs) and MG-181 (Claude remote and local Qwen arms);
  the classifier in `include/midigenesis/ai/smoke_evidence.h` only reads those records. Limitation: a loopback
  endpoint alone cannot prove a real local server, so a real local claim also needs the full provenance set (commit,
  timestamp, completed status, reported usage, response model equal to the configured model) and no mock marker;
  a Claude provider on a loopback endpoint is always a fake server.

## Feature notes: MG-293 composer workbench

- **Sources:** none new (no S140+ entry was needed). `feature_map` records MG-293 as internal UI integration of
  existing features. The workbench reuses the project's own contracts: MG-159 transactions (revision check, lock
  refusals, undo snapshot), MG-183 tool registry (read-only listing), the built-in role profiles and the MG-216
  independent critic (measured findings only).
- **Design decisions:** the plan is stored as canonical MGL text in the piece metadata so one studio undo step
  restores plan and piece; approval installs exactly the compared candidate and is refused when the piece or the
  proposal changed since the comparison or when any locked material would differ (lock digest).
- **Provenance:** proposals are offline algorithmic (no model, no provider, no network) and are labelled so; the
  fixture plan is original.
- **Limitations:** proposals are simple deterministic edits (chord substitution from the same progression, a velocity
  offset, a phrase regeneration); they make no claim of musical improvement. Audition renders offline; listening
  judgements are human-only and not claimed.

## Feature notes: MG-294 instrument preview

- **Sources:** registered S086 (General MIDI: channel 10 is percussion, programs select instruments) defines the
  instrument identity (instrument set, channel, bank 128 on the drum channel, program). S037/S038 (MUSHRA, BS.1116)
  frame any later human listening comparison of renders; no listening test was run and none is claimed.
- **Primary technical references (official, not literature):** FluidSynth v2.6.3 public headers in the official
  release zip (`fluidsynth/settings.h`, `synth.h`, `misc.h`, `log.h`) for the entry-point signatures and settings
  names (`synth.sample-rate`, `synth.gain`, `synth.reverb.active`, `synth.chorus.active`, `synth.cpu-cores`,
  `synth.polyphony`); Microsoft `LoadLibraryExW` documentation for the restricted search flags
  (`LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS`).
- **Provenance:** FluidSynth 2.6.3 (LGPL-2.1-or-later) and FluidR3_GM (MIT) were verified from official sources
  (versions, sizes, SHA-256, license texts) and installed outside the repository; neither is copied or bundled.
  The test substitute library `tests/tools/fake_fluidsynth.cpp` is original code that only shares the C function
  names and signatures; it never counts as a real render.
- **Limitations:** real renders record measured facts only (hashes, durations, peak/RMS, non-silence,
  determinism). Audibility, sound quality and the local speaker check are human-only and pending.

## Feature notes: MG-299 packaging and licensing

- **Sources:** existing S082 (Qt LGPL obligations) and S073 (Anthropic Commercial Terms); new S171 (the Qt 6.11.1
  installation's license file: LGPL-3.0 section 4 shared-library mechanism; Installation Information only for
  User Products), S170 (the Visual Studio 18 `Redist.txt`, which only points to the online distributable-code
  list) and S172 (the local Qwen GGUF metadata, which carries no license key). All three were read offline.
- **Result:** every distribution statement is a classified claim in `docs/lab/engineering/licenses-review/distribution-claims.json`
  (checked by `mg_repo_check distribution`, CTest `governance.distribution`); the LGPL source mechanism, VC++
  redistribution, Qt attribution completeness, publication and local-model license wording are open owner
  decisions OD-1..OD-5 in `docs/lab/engineering/licenses-review/packaging-review.md`; the clean Windows install is pending human
  validation.
- **Limitations:** license facts, not legal advice; the online VC++ list and the Qwen model card were not read.
- **Owner decisions 2026-11-30 (amendment):** two read-only page fetches added S200 (Microsoft's Visual Studio 2026
  distributable-code list: any unmodified file under `VC\redist` except `debug_nonredist`; the 8 shipped CRT DLLs
  are byte-identical to `Microsoft.VC145.CRT`, so DC-06 is verified) and S201 (the official Qwen3.8-27B model card,
  which states apache-2.0; user docs now name `qwen/qwen3.8-27b` in LM Studio as a tested example). OD-1 is a
  written offer in the notices (checked element by element), OD-4 is an owner hold (no tag, release or
  publication), and OD-3 stays open: Qt's overview lists every Windows component but not their copyright notices
  and license texts. Counsel review is still advised before any public release.

## Feature notes: MG-295 MIDI production enhancements

- **Sources:** new S150 (MIDI 1.0 controller table: bank select 0/32, data entry 6/38, increment/decrement and
  NRPN/RPN 96-101, channel mode 120-127, undefined 20-31) decides the reserved controllers and the `cc-basic`
  articulation controller 20; S151 (MIDI 1.0 message summary: message lengths, pitch bend 14-bit LSB first, centre
  2000H) bounds lane values and the independent reader; S152 (Ableton Live 12 manual 5.2 "MIDI Files": import from
  the browser or Create > Import MIDI File, insert-marker placement) defines the human DAW procedure. Existing S085
  (SMF RP-001 page; document not in the repository) and S086 (General MIDI page) are context; the GM program-name
  table is metadata only and independently maintained.
- **Design (ours, not attributed to sources):** keyswitch-or-controller articulation maps written only at changes,
  chords decided by their lowest note; lanes with step or exact rational linear interpolation; stems that repeat the
  song's conductor track so every stem has the same tempo map and end; `mg.stems` v1 metadata; a per-export DAW
  checklist generated from the metadata. Vendor articulation sets were not consulted (Steinberg and Apple help pages
  returned navigation text only) and none are reproduced.
- **Oracle:** `tests/oracles/smf_reader_independent.py` is written from the SMF chunk/VLQ/running-status structure,
  does not import or copy any repository parser, and re-derives every metadata value, keyswitch and lane event.
- **Limitations:** the real Ableton Live 12 import is human-only and pending; no DAW behaviour, listening result or
  sample-library compatibility is claimed.

- **MG-242 Spectral and acoustic mappings** (spec `specs/242-mg-242-spectral-and-acoustic-mappings/research.md`):
  - S112 Fletcher (1964), J. Acoust. Soc. Am. 36(1):203-209 - stiff-string partials f_n = n f0 sqrt(1 + B n^2).
  - S113 Fletcher and Rossing (1998), The Physics of Musical Instruments, 2nd ed. - ideal string modes, harmonic series, beats.
  - Equal temperament with A4 = 440 Hz is a definition; quantization is to the nearest note (halves up) with partials admitted only within 30 cents. Stiffness values, period pairs, detunings and phases are original fixtures.
  - Limitations: bibliographic verification only; idealised physics, no audio analysis, no instrument, listening or perceptual claim.
- **MG-243 Minimalism and phase** (spec `specs/243-mg-243-minimalism-and-phase/research.md`):
  - Existing S058 Cohn (1992) - beat-class view of phasing (a cell as slots mod N; the offset returns to 0 after N shifts); existing S059 Reich (2002) - the general idea of an audible gradual process; S021 context only. No new source.
  - Generic process techniques only (additive, subtractive, gradual phase shift, rhythmic permutation, register accumulation); cells are seeded and original; no named work is imitated and no pattern is copied.
  - Limitations: no listening or perceptual claim.
- **MG-244 Algorithmic form** (spec `specs/244-mg-244-algorithmic-form/research.md`):
  - Existing S017 Caplin (1998) - context for exposition / development / recapitulation and the return of the main theme (the strategy is a simplified, labelled "sonata-inspired" bar plan); S011 (repetition as hard constraints) and S053 (rule-generated form with exact lengths) as context. No new source.
  - Rondo, variation set, arch, passacaglia and ground-bass schemes are general, long-established forms implemented as one-bar-unit plans with exact, tested returns; themes are seeded and original; no work is quoted.
  - Limitations: simplified bar-level forms without modulation or cadence planning; no listening or perceptual claim.
- **MG-245 Narrative energy planning** (spec `specs/245-mg-245-narrative-energy-planning/research.md`):
  - Existing S009 Farbood (2012): register decision followed - tonal tension kept separate from a composite narrative-energy curve; the composite here is the per-bar mean of note density, dynamics (velocity) and register. Existing S062 Braga et al. (2025): per-section target curves compared by distance; here per-bar targets with an exact bound. S011 as context. No new source.
  - Energy model (exact, from notes): E = (onsets / N + (velocity - 40) / 80 + highest rank / (P - 1)) / 3; realisation error bound (1 / N + 1 / 160 + 1 / (2 (P - 1))) / 3. Harmony is not used for note choice; no interactive curve editing.
  - Limitations: an arrangement-intensity proxy, not perceived tension or emotion; no listening or perceptual claim.
- **MG-246 Orchestration textures** (spec `specs/246-mg-246-orchestration-textures/research.md`):
  - Existing S060 McAdams, Goodchild and Soden (2022): register decision followed - stratification as non-overlapping register bands (register partition, sparse-to-dense), segmental contrast and antiphony as group changes at boundaries (timbral handoff, antiphonal choirs). Existing S061 Huron (1989) as context for limiting concurrent layers (three in register partition; four only in the last sparse-to-dense section). S048 as context. No new source.
  - Roles are encoded in the single note list by band over scale ranks (band i of B = ranks floor(i P / B) .. floor((i + 1) P / B) - 1), onset grid, duration and velocity, and are checked exactly from the notes; doubling, handoff, antiphony, layering and foregrounding are general practice with original constants; no named work or performer is imitated.
  - Limitations: colours and choirs are declared encodings, not timbre; no instrument ranges (MG-247); no listening or perceptual claim.
- **MG-247 Instrument idioms** (spec `specs/247-mg-247-instrument-idioms/research.md`):
  - Existing S060 (segmental contrast between registers for call/response, stratified divisi parts) and S061 (at most three divisi parts) as context. No new source.
  - Piano hand span (one octave, hands not crossing), violin-section divisi spacing (3-12 semitones), standard guitar tuning E2 A2 D3 G3 B3 E4 with frets 0-12 and a four-fret window, wind breaths (phrases of at most 8 beats plus a half-beat rest) and brass call/response are simplified general-practice defaults recorded as project values, not claims from a cited source; each is an exact check on the notes with stated exceptions (inversion bass, scale-pitch divisi fallback, open strings, final phrase without breath).
  - Limitations: no playability guarantee beyond the stated constraints; sounding pitches only; no player test, listening or perceptual claim.
- **MG-248 Expression generation** (spec `specs/248-mg-248-expression-generation/research.md`):
  - Existing S026 Friberg, Bresin and Sundberg (2006): register decision followed - expression as independent deterministic rules (phrasing, articulation, ensemble timing) applied to a score; one rule per strategy with fixed quantities. Existing S027 Todd (1992) as context for phrase-tied dynamics (here a linear rise per two-bar phrase). No new source.
  - Rules are exact and recomputed in tests from a base line reproduced from the same stream: crescendo 56 + round(48 (t - ps) / (pe - ps)); accents 60 + 12 w + 12 for melodic peaks; ritardando map x / 2 + x^2 / 2 in cadence bars; rubato map with r in {0.1, 0.2, 0.3} keeping bar lines; legato/staccato alternation ending legato; shared +-beat / 16 ensemble deviations off the bar lines. Note lifecycle (pitches, order, count) and global duration are preserved.
  - Limitations: timing is expressed as note positions, not tempo-map changes; constants are original; no perceptual or "human-like" claim and no listening evaluation.
- **MG-249 Transition generation** (spec `specs/249-mg-249-transition-generation/research.md`):
  - Existing S060 McAdams, Goodchild and Soden (2022) as context for segmental grouping at section boundaries; here every device is confined to an exact window (the last `window_bars` bars) ending at the boundary. GM percussion keys follow the project's existing drum strategies (S086 notes that the GM tables are independently maintained). No new source.
  - Exact rules: pivot triad shared with the chord before the window and the arrival chord; thinning gaps 1, 1, 2, 2, 4, 4 ... half beats; pickup repeating the opening motif's durations and rank steps, ending a step from the arrival root; tom fill on quarter beats with toms descending in six segments and velocity 70 + floor(50 j / M); dropout of the upper layer; stepwise sweep to the register edge; quarter-beat ramp with velocity 60 + floor(60 (j + 1) / M). No note crosses the window start; the last note ends at the boundary.
  - Limitations: general devices with original constants; no fill or passage is copied; no claim about perceived tension or expectation; no listening evaluation.

## Composer orchestration implementation notes (MG-202..MG-205)

- **MG-202 Composition state** (`include/midigenesis/orchestration/state.h`): immutable shared snapshots
  (plan, score, motif library, timeline, constraints, locks). Every change is staged on a private copy and published
  only by a matching user approval while its base is current, so a stale change is refused rather than overwriting.
  An independent lock invariant covers transactions, plan revisions and reverts. No external source needed
  (internal data model).
- **MG-203 Lead composer**: plans the form in 4-bar groups, narrative roles, energy shapes and harmony templates with
  cadence goals from a brief. Explicit fields become hard user constraints; its own decisions become soft constraints
  with a rationale. Sources: S043 and S044 (planning by musical function), S017 (formal-function vocabulary only),
  S062 (narrative tension arcs as a direction). Weights, curves and templates are original.
- **MG-204 Music theorist**: key-relative roman-numeral analysis with harmonic function, explained exceptions
  (resolving secondary dominants, modal mixture), retrogressions, static harmony, section-end cadences against MGL
  cadence goals, and the tonal target. Every finding names its bar and chord. Sources: S016 (key and harmony
  inference), S006 and S018 (style-relative expectation, so departures are explained rather than forbidden), S001
  (resolution practice).
- **MG-205 Melody specialist**: hooks, single-apex phrase arcs, contrasting themes and constrained revisions
  (locked positions, preserved head motif, range, scale, leap limit, tonic ending, raised apex). Candidates are scored
  with the MG-225 expectancy model. Sources: S004 and S005 (implication-realization, gap-fill), S003 and S006
  (expectation). Rules and patterns are original.
- All four roles are Qt-free, deterministic and fully offline. A provider is optional, called once per budget with a
  symbolic payload; its answers are validated, and any problem falls back to the offline result. Mock providers are
  labelled as protocol tests, never as real models.

## Specialist roles implementation notes (MG-206..MG-209)

- **MG-206 Harmony specialist**: bar-, section- and track-linked harmony review (harmonic rhythm, key changes,
  voicing checks of harmony-role tracks). Progression candidates come from the catalog MG-227 harmonic maps; locked
  bars are kept; each candidate is dry-run on a private copy (chord revisions plus harmony-track regeneration) and
  ranked by valid voicings. Modulations become plan revisions with pivot and V-I arrival. Voicing rule:
  chord-tone completeness, root, upper spacing within an octave, register. Sources: S002 (perceptual derivation of
  voice-leading rules), S014 (voice-leading distance), S016 (key and harmony inference), S008 (pivot regions, as
  rationale only). Thresholds and ranking are original; no progression is copied.
- **MG-207 Rhythm specialist**: meter-aware sixteenth grid with five weight levels per bar (compound and odd eighth
  meters grouped in threes / twos plus three), per-track bar profiles (density, syncopation, accent alignment,
  off-grid), track coincidence and unison, and distinct candidate rhythms (Jaccard distance >= 0.2) from catalog
  rhythm/groove strategies, dry-run on private copies. Sources: S019 (metrical hierarchy), S022 (syncopation
  measures), S021 (grid and onset sets), S020 (syncopation and groove, motivation only). Weights and thresholds are
  original; no perceptual claim, no groove template or recording.
- **MG-208 Bass specialist**: register, chord tones and roots at chord changes, exact-onset kick alignment (GM 35/36),
  near-miss flams and low-register collisions (unisons and semitone classes below middle C, octaves allowed), each
  linked to bar and tracks; candidates from catalog bass strategies dry-run on private copies and kept only inside the
  register, without collisions of non-locked notes and at least 0.1 apart; locked patterns survive. Sources: S060
  (grouping and masking), S061 (voice denumerability), S020 and S025 (bass and kick coordination, motivation only).
  Rules of thumb, not perceptual measurements; no transcribed bass line.
- **MG-209 Percussion specialist**: playability review (GM channel 10, keys 35..81, sixteenth / sixteenth-triplet
  grid timing within PPQ/24, duplicates, two hands and two feet, open/closed hi-hat), hits per bar and section-end
  fills; genre-sensitive candidates (genre profile drum strategy first, MG-250) filtered for playability, a
  hits-per-bar range and requested fills. Sources: S086 (GM page; its recorded limitation applies and no verification
  of the percussion table is claimed), S021 (grid onsets), S020 (microtiming, motivation only). Limb model and
  thresholds are original rules of thumb; no recordings or named patterns.
- **MG-210 Counterpoint specialist**: voice-pair review (single-line track pairs; two-voice tracks split by pitch
  continuity) for crossings, parallel perfects, strong-beat dissonance (prepared suspension), weak-beat stepwise
  dissonance, dissonance share, spacing and similar-motion runs under named, overridable styles (`species`, `free`).
  Candidates come from the registered counterpoint and canon strategies and are kept only with zero style violations.
  Sources: S001 (species rules), S002 (perceptual basis for avoiding parallels and crossings), S061 (voice separation
  by proximity). Thresholds are original defaults; within one track, crossings are visible only where continuity
  requires them.
- **MG-211 Orchestrator role**: instrument resolution from the MG-030 table (plan instrument, program, role default)
  and constraints (range, polyphony, articulation) by bar and track; per-section role balance over foreground,
  harmony, bass and rhythm layers with crowded or missing foreground, register masking of the foreground and doubling
  (informational). Recoloured or re-textured parts come from the registered orchestration, idiom and voice-leading
  strategies and are kept only within the target instrument's constraints and without masking, crowding or
  unrequested foreground doubling. Sources: S060 (orchestral grouping), S002 (streaming). Thresholds are original
  symbolic defaults; instrument values are playable estimates.
- **MG-212 Expression specialist**: per-track/section profiles with arbitrary velocity and timing jitter measured as
  reversals of the residual after removing the metric-weight pattern (accent patterns are not jitter), flat dynamics
  and clipping. Six deterministic, bounded shapes (phrase arch, crescendo, diminuendo, metric accent, cadence
  ritardando, articulation contrast) keep pitches and order, never use a seed, and are applied as MG-155 exact note
  directives in a plan revision whose dry run must reproduce every note outside the shaped bars. Sources: S026 (KTH
  rule system), S027 (dynamics and phrase structure). Constants are original; no perceptual claim.
- **MG-213 Transition specialist**: boundary analysis (energy change, pickups, fills, general pauses, dominant /
  common-tone / missing harmonic connection, crossing notes) with abrupt-change, harmonic-gap, hanging-note and
  out-of-range findings. Bridges use only the registered transition strategies, regenerate only the one-bar window
  and restore the planned engine in the same transaction; candidates are kept only with zero out-of-range events, no
  change outside the window and the requested device confirmed. Sources: S017 (formal functions at boundaries), S060
  (grouping across boundaries, as cited by the catalog strategies). Detectors and thresholds are original defaults.
- **MG-214 Form specialist**: transposition-invariant symbolic self-similarity of the pitched material of every pair
  of sections classifies each section as theme, return (>= 0.8), development (between), contrast (<= 0.3) or empty and
  yields a letter scheme; the climax is the single highest declared energy. Form-aware checks (no return, no contrast,
  no climax, early climax) and recurrence constraints from a `form` scheme or the request are reported as met,
  violated or unknown. Devices: an exact theme return through the MGL theme mechanism built from the piece's own
  notes, contrast with a registered strategy of the track role, development with the MG-244 algorithmic-form
  strategies, and a minimal energy revision for the climax; each is dry-run and confirmed by the same measurement.
  Sources: S017 (formal functions), S028 (novelty from self-similarity, applied here to notes, not audio), S062
  (narrative tension arc). Thresholds are original, uncalibrated defaults; no listening claim.
- **MG-215 Genre specialist**: explicit style targets of an MG-250 catalog profile (tempo range, metre, key mode,
  harmonic rhythm, roles, the profile strategy per track, and the advisory MG-261/264/265 metric ranges of the
  matching style, localized to bars), each met, missed, excepted or unknown; profile selection by request, genre
  intent or best core-target match; transparent exceptions (target, reason, owner, origin) from the request or from
  conflicting hard intent constraints, never adapted; tempo and strategy adaptation under locks. Style hints naming an
  artist or work are refused. Sources: S018 (culture-dependent expectations), S020 (style-dependent groove responses).
  Targets are conventions, not quality or authenticity.
- **MG-216 Independent critic**: structured findings are MG-272 localizations of registered metrics (bar, track and
  phrase slices with value, typical value, deviation, severity, confidence, supporting notes, lock flag, suggested
  role and advisory suggestion); unknown metrics are listed, never scored; no output claims listening and the basis
  states that no audio was rendered. Independence by construction: the input holds only the score, the intent
  constraints and explicit context, which never changes the findings. Findings convert to the MG-281 critique schema.
  Sources: the metric families' own register entries as mapped for MG-216; no new measure.
- **MG-217 Revision specialist**: independent-critic findings with a bar window become minimal patches (one
  `regenerate_phrase` of one track over the finding's bars with the planned engine and a new seed), kept only when
  nothing outside the window changes, the finding's deviation shrinks on re-localization, and no guarded objective
  (default: registry advisory bands of the critic's metrics) drops beyond the user's tolerance; variants are ranked by
  MG-274 Pareto fronts. Locked, protected and track-wide targets are skipped with reasons. No external source is
  needed for the revision policy (register entry for MG-217); MG-274 cites S111.


## Feature notes: MG-254 advanced generator composition

- **Sources:** none new. `feature_map` records S043 and S044 for MG-254. They are cited only for design lineage: the
  functional decomposition of generation systems into melody, harmony, rhythm and arrangement functions (S044) and
  hybrid systems that chain methods (S043). No empirical claim from either source is relied on.
- **Method:** declarative stage list (a DAG by construction), static pitched/percussion typing, stage-local seeded
  substreams, structural SHA-256 fingerprints and transactional, lock-aware application. Motif transforms
  (inversion, retrograde, augmentation, diminution, sequence) are textbook technique already credited in MG-223;
  the follow (chord-tone bass) and rhythm/pitch combination rules are original defaults documented in
  `docs/lab/reference/guides/engines.md`.
- **Limits:** fingerprints and tested identities describe note data only; no listening or quality claim is made.

## Feature notes: MG-255 generator discovery lab

- **Sources:** none new. `feature_map` records S043, S044, S051, S054 and S063 for MG-255. Used for method lineage
  only: generate-and-test loops over generator parameters (S043, S051), generators as interchangeable functions
  (S044), and reporting what a system does for creators rather than proxy quality claims (S063). S054 is not relied
  on by the implementation. Ranking reuses MG-274 (S111); diversity reuses the MG-253 descriptor (S032).
- **Method:** deterministic enumeration (strategy x parameter sample x seed, budgeted), automated checks (typed
  refusal, note validity, identical re-run, provenance), symbolic metrics of a single-track composition in the
  catalog fixture context, MG-273 calibrated or explicit bands as MG-274 target objectives, Pareto ranking with
  unknowns incomparable, shortlist without MG-253 near-duplicates. Promotion is data in `docs/lab/promoted.json`,
  never loaded implicitly.
- **Limits:** calibrated bands describe the project's synthetic calibration pieces, not real-world styles; reviews
  in committed cycles are the implementing agent's documented reviews, not owner approvals; no listening or
  quality claim is made. "Claude-assisted" research is recorded as brief authorship only; the lab is offline.

## Feature notes: MG-256 generator UX

- **Sources:** none. `feature_map` records MG-256 with the rationale that the generator UX exposes the project's own
  registry in GUI and CLI; no external claim is made.
- **Method:** one query rule shared by the studio and the CLI (case-insensitive AND over words in id, name, category,
  description and provenance; category, role and seed-policy filters); previews are one-stage MG-254 pipelines, so a
  preview and its application are the same computation; A/B comparison reuses the MG-276 difference table of
  registered symbolic metrics (values and differences only). Pins use a closed JSON format shared by studio settings
  and the CLI.
- **Limits:** no audio preview of strategies in the panel (MIDI export and the existing transport cover listening by
  the user); no perceptual or quality claim.

- **MG-218 Agent coordination**: 20 documented role contracts (stage, responsibilities, inputs, outputs, limits); the
  new harmonic analyst, rhythmic analyst and mix/texture reviewer are backed by the existing MG-204/206, MG-207/209 and
  MG-208/211 symbolic reviews (no audio, no mix claims). A deterministic coordinator runs roles in stage order over the
  MG-202 state; the reviewer merges by dry-run footprints (first wins, invalid rejected) and only stages; stale
  proposals untouched by an approved change are re-staged. Budgets bound steps, provider calls, tokens, proposals and
  findings; the run log is bounded and redacted. Parallel analysis runs offline; provider calls stay sequential,
  following the tool-use guidance of disabling parallel tool use initially (S069). The rules are internal policy.
- **MG-219 Critique iteration**: bounded critique -> revise rounds on a private copy (MG-216 critic, MG-217 minimal
  patches); a round is accepted only when the measured finding load (sum of |deviation|) drops by the margin without
  more findings, otherwise it rolls back; stops at the round limit, stagnation, no finding or candidate, provider or
  time budget, or cancellation. Every round is traceable (before/after revisions and measurements) and any accepted
  round is a reproducible rollback proposal through MG-202. The internal critic is a feedback mechanism, not a
  self-certified judgment (S036); accepted rounds are candidates for audition, not quality claims (S063).
- **MG-220 Context compression**: deterministic symbolic summaries (bar features per bar, per run of identical bars or
  per section, section anchors, motif library, track summaries) within a byte budget; every lock and reference id is
  kept or the summary is refused; role-needed classes are kept and only unneeded optional classes are dropped; exact
  notes are retrieved on demand. Token budgets use a labelled four-bytes-per-token estimate while accounting relies on
  reported usage (S071) and no price constants are shipped (S074).
- **MG-221 Composer session UI**: studio dock over the MG-218 coordinator (session from a brief or the MGL plan, plan,
  findings, proposals with footprints and decisions, run log, budgets, approve/reject through MG-202 with one undo step,
  cancel); offline by default, provider use only after MG-171 consent, mock providers labelled as protocol tests.
  No external source is needed (internal presentation, per the register map).

## Feature notes: MG-297 offline release regression

- No external source is needed (per the register map). The endpoint observer's only platform facts are the
  IP Helper table classes and row layouts (`TCP_TABLE_OWNER_PID_ALL` = 5, `UDP_TABLE_OWNER_PID` = 1,
  `MIB_TCPROW_OWNER_PID`, `MIB_TCP6ROW_OWNER_PID`, `MIB_UDPROW_OWNER_PID`, `MIB_UDP6ROW_OWNER_PID`), read offline
  from the installed Windows SDK 10.0.26100.0 headers `iprtrmib.h`, `tcpmib.h`, `udpmib.h` and `iphlpapi.h`.
- Independent oracle for classification: loopback is 127.0.0.0/8 (RFC 1122) and ::1 (RFC 4291), IPv4-mapped forms
  included; the self-test's positive control is a child process connecting to itself on loopback, observed with
  loopback disallowed, so detection is proven without any traffic leaving the machine.
- Limitation stated with the result: a polling observer can miss a connection opened and closed between two
  samples outside the proxy path (details in docs/lab/engineering/release/offline-regression.md).
