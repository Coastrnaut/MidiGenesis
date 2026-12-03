"""Round 6 design block A5: metamorphic robustness (phase W, theme T24) and metric construct validity (phase X, T25).

Feature ids R6-136..R6-150, experiments E41..E44. Research basis verified via the Crossref API on 2026-12-03:
Chen, Kuo, Liu, Poon, Tse, Zhou 2018 "Metamorphic Testing: A Review of Challenges and Opportunities",
  ACM Computing Surveys 51(1), doi:10.1145/3143561
Segura, Fraser, Sanchez, Ruiz-Cortes 2016 "A Survey on Metamorphic Testing", IEEE TSE 42(9), doi:10.1109/TSE.2016.2532875
Claessen, Hughes 2000 "QuickCheck", ICFP 2000, doi:10.1145/351240.351266
MacIver, Hatfield-Dodds et al. 2019 "Hypothesis: A new approach to property-based testing", JOSS, doi:10.21105/joss.01891
Campbell, Fiske 1959 "Convergent and discriminant validation by the multitrait-multimethod matrix",
  Psychological Bulletin 56(2), doi:10.1037/h0046016
Cronbach, Meehl 1955 "Construct validity in psychological tests", Psychological Bulletin 52(4), doi:10.1037/h0040957
Yang, Lerch 2020 (online 2018) "On the evaluation of generative models in music", Neural Computing and Applications
  32, doi:10.1007/s00521-018-3849-7

Extends, does not duplicate: R6-006 (per-metric validity record, src/analysis/metric_validity.cpp and
metric_catalog.cpp), the MG-287 validity study already in metric_validity.cpp (tempo/velocity invariance, one-level
pitch-shuffle known groups, gaming probe), E09 (seed variance, ICC) and E10 (composite exploitation). This block adds
the relation library, shrinking, graded planted levels, the multitrait-multimethod matrix, redundancy clustering and
the metric cards that carry every result. All paths under src/analysis/metamorphic*, src/analysis/transform_suite_
constructs.cpp, src/analysis/metric_cards*, src/cli/studio_validity*.cpp, tests/r6/metamorphic/ and scripts/r6/validity/
are new files.
Review fixes: one command table (finding 2: `midigenesis_ws studio validity <verb>`, files src/cli/studio_validity*.cpp
under the studio_*.cpp collection rule, finding 3); one exit-code table (finding 13: verdicts in `result.outcome`);
one statistics package (finding 5: scripts/r6/stats/ from R6-002, R6-121 and R6-124); one planted-fixture generator
(R6-145 adds construct classes to the R6-018 planting library); E43 is a sensitivity check and E44 infers at the song
level (24 songs) on the untouched corpus with planted levels reported separately (finding 8); R6-139 and R6-147 no
longer reference each other (cards are a subcommand R6-147 adds, finding 7).
"""
from r6_features import F, PH, THEMES, R, FIX
from r6_themes import th, OFF
from r6_experiments import X

PH.update({
    "W": "Round 6 metamorphic robustness",
    "X": "Round 6 metric construct validity",
})
THEMES.update({
    "T24": "Metamorphic and property-based robustness",
    "T25": "Metric construct validity",
})

B_MT = "Basis: Chen et al. 2018, doi:10.1145/3143561; Segura et al. 2016, doi:10.1109/TSE.2016.2532875"
B_QC = "Basis: Claessen & Hughes 2000, doi:10.1145/351240.351266; MacIver et al. 2019, doi:10.21105/joss.01891"
B_MTMM = "Basis: Campbell & Fiske 1959, doi:10.1037/h0046016; Cronbach & Meehl 1955, doi:10.1037/h0040957"
B_YL = "Basis: Yang & Lerch 2020, doi:10.1007/s00521-018-3849-7"
RELS = ("transposition (+/-1..11 semitones), tempo scaling (x0.5..x2), time shift (whole bars and sub-beat offsets), "
        "track reorder, MIDI channel remap (drum channel 10 held fixed), enharmonic respelling (MGL note and chord "
        "spellings) and section reorder (MGL SECTION order)")

# ---------------------------------------------------------------- themes
th("T24", "C13-R1, C20-R2, C20-R3, C03-R1, C03-R3, C15-R4, C16-R3, C01-R1, C01-R3",
   "Engines, analyzers and metrics obey declared metamorphic relations (" + RELS + "): invariant metrics do not move, "
   "equivariant outputs move by the stated map, and the offline plan path extracts the same explicit brief fields from "
   "deterministic paraphrases of a brief (E41, E42). " + B_MT + ".",
   "Any component whose declared relation is violated beyond its stated tolerance on the frozen set (E41), or explicit-"
   "field agreement under paraphrase below 0.90 for any field (E42).",
   "Identity transform (same input twice) as the no-change baseline; an undeclared random relation as a negative "
   "control that must be flagged; original brief vs paraphrase on the offline parser, the mock provider and the "
   "replay arm.",
   OFF,
   "No oracle says what a correct metric value or plan is, but relations between runs can be checked without one; "
   "MG-287 covered only tempo and velocity on 5 metrics. Shrunk counterexamples turn a failure into a located bug.",
   "Support: C13/C20 may say the registry and engines were checked against named relations with counts. Null: "
   "relations reported as checked at this n with no violations found and the detectable rate stated. Contrary: each "
   "violating metric or engine is named, its card says `relation failed`, and the claim is narrowed.")

th("T25", "C13-R1, C13-R2, C13-R4, C14-R1, C14-R2, C15-R2, C15-R3, C17-R2",
   "Metrics respond in the declared direction and monotonically to their own construct as constructed by a frozen "
   "generator committed before any metric code changes (E43, a sensitivity check, not construct validity), and on the "
   "untouched corpus metrics of the same declared construct correlate more than metrics of different constructs, with "
   "the >=100 registered metrics reducing to a stated effective number at the song level (E44). " + B_MTMM + "; " + B_YL + ".",
   "A metric with a declared construct fails its known-groups contrast (AUC CI includes 0.5) or is non-monotone "
   "(Spearman rho across levels < 0.8); mean convergent correlation not above mean discriminant correlation (E44).",
   "Planted level 0 (untouched) as baseline; shuffled level labels as permutation null; a constant and a random "
   "metric as known-bad controls; per-family split as the MTMM method factor.",
   OFF,
   "C13 says construct capture must be checked per metric, and only 5 of about 110 have been; the paper counts "
   "metrics without saying how many measure distinct things. Limits stated up front: planted levels and construct "
   "labels are written by agents from definitions, so E43 shows sensitivity to constructed quantities only, and E44's "
   "convergent-discriminant contrast rests on declared constructs over 24 songs.",
   "Support: C13 cites per-metric known-groups, monotonicity and the effective number with intervals. Null: metrics "
   "listed as unchecked or undetermined on their cards. Contrary: failing or redundant metrics named; the metric count "
   "in the paper is replaced by the effective number.")

# ---------------------------------------------------------------- W metamorphic robustness
F(136, "Metamorphic relation library", "W", [R + "001"], "T24", "build", "offline",
  ["C13-R1", "C20-R2", "C03-R1"], [],
  ["src/analysis/metamorphic_relations.cpp", "include/midigenesis/analysis/metamorphic_relations.h"],
  "A Qt-free library of score transforms with declared expectations: " + RELS + ". Each relation has a typed "
  "transform on Composition (and, for spelling and section order, on the MGL document), an inverse where one exists, "
  "and an expectation kind per component class: `invariant` (value unchanged within tolerance), `equivariant` (output "
  "moves by the stated map, e.g. pitch +k, seconds x1/s, per-track values permuted), `known-change` (direction "
  "stated) or `undeclared` (no claim)",
  ["core.r6_metamorphic_transforms", "core.r6_metamorphic_inverse"],
  "Every relation round-trips through its inverse to a byte-identical SMF on the R6-004 songs; drum channel 10 is "
  "never remapped; enharmonic respelling of every MGL note and chord spelling compiles to the same SMF in the "
  "engine-free case; tests named here pass",
  ["core.r6_metamorphic_transforms log", "docs/round6/contracts/metamorphic-relations.md"],
  "Behaviour: every metamorphic relation used in Round 6 is one named, inverse-checked transform with a declared "
  "expectation (C13-R1, C20-R2). " + B_MT + ".",
  "A transform fails its own inverse round trip, or changes anything other than what it declares.",
  "R6-004 MGL songs plus small constructed scores in tests/r6/metamorphic/fixtures/ (written for the project).",
  [("Which transposition range?", "+/-1..11 semitones; notes leaving MIDI 0..127 make the case `inapplicable`, "
    "counted, never clamped silently."),
   ("Sub-beat time shift?", "Declared `known-change` for metre-position metrics and `invariant` for pitch-only "
    "metrics; whole-bar shifts are `invariant` for bar-relative metrics."),
   ("Tempo scaling grid?", "x0.5, x0.75, x1.5, x2 on the tempo map only; tick positions unchanged."),
   ("Enharmonic respelling where?", "MGL level (note names and chord symbols) because Composition stores MIDI "
    "numbers; the Composition-level case is the identity."),
   ("Section reorder scope?", "Permutations of SECTION blocks in MGL that keep the first section first; "
    "section-local values must permute, song-level recurrence metrics are `undeclared` unless the card says otherwise.")],
  "mg_core analysis module (Qt-free, no network): pure functions over core::Composition and mgl::Document; uses "
  "mgl::transposeHarmony (src/mgl/harmony.cpp) where it applies. Header under include/midigenesis/analysis.")

F(137, "Property-based harness with seeded generation and shrinking", "W", [R + "136"], "T24", "build", "offline",
  ["C20-R3", "C13-R1"], [],
  ["src/analysis/metamorphic_harness.cpp", "include/midigenesis/analysis/metamorphic_harness.h",
   "tests/r6/metamorphic/harness/"],
  "Seeded random score generator (tracks, metre, tempo map, notes, drums, sections) with size control, a relation "
  "runner that applies a transform to generated or fixture inputs and compares the declared expectation, and an "
  "integrated shrinker that reduces any failing case (drop tracks, bars, notes; shorten durations; lower size) to a "
  "minimal counterexample saved as MGL plus SMF with its seed; every run reports cases tried, inapplicable cases and "
  "the violation rate the run could detect (rule of three upper bound when none are found)",
  ["core.r6_property_harness", "core.r6_property_shrink", "core.r6_property_planted_bug"],
  "A planted bug (a metric that reads absolute pitch while declared transposition-invariant) is found within 200 "
  "cases and shrunk to at most 4 notes; a correct metric passes 1,000 cases; same seed gives the same cases and the "
  "same counterexample byte for byte",
  ["tests/r6/metamorphic/harness/counterexamples/ (planted-bug sample)", "core.r6_property_harness log"],
  "Behaviour: any relation violation is found by seeded search and reported as a minimal, replayable counterexample, "
  "and a clean run states what violation rate it could have detected (C20-R3). " + B_QC + ".",
  "The planted bug is not found, or the shrunk case does not reproduce the failure.",
  "Generated scores from seeds of the 20261203 family; planted-bug metric lives in the test only.",
  [("C++ or Python?", "C++ in mg_core so the shrinker can call metrics and engines in process; Python only reads "
    "the JSON it writes."),
   ("Shrinking strategy?", "Greedy delta-debugging passes in fixed order (tracks, sections, bars, notes, durations, "
    "values toward simple ones) until a fixpoint; at most 2,000 shrink steps, recorded."),
   ("Floating-point tolerance?", "Per metric from its card (default absolute 1e-9 for `invariant`); stated in each "
    "report row."),
   ("Default case count?", "1,000 per relation and component class in ctest; E41 sets its own count in the frozen "
    "entry.")],
  "mg_core analysis module (Qt-free); deterministic PRNG (splitmix64) seeded per case; no wall-clock dependence; "
  "counterexamples written through the existing SMF and MGL writers.")

F(138, "Relation declarations for every registered metric", "W", [R + "136", R + "006"], "T24", "build", "offline",
  ["C13-R1"], [],
  ["src/analysis/metric_cards_relations.cpp", "include/midigenesis/analysis/metric_cards.h"],
  "For each registered metric (about 110) declare its expected behaviour under each relation of R6-136 "
  "(invariant / equivariant with map / known-change with direction / undeclared) with a one-line reason derived from "
  "the metric's formula, units and scope in the registry; `undeclared` is allowed and counted, never guessed",
  ["core.r6_metric_relation_declarations"],
  "Every registry id has a declaration row for every relation (count equals registry size x relation count); a "
  "declaration referencing an unknown id fails; at least the 5 MG-287 metrics carry the tempo and velocity "
  "expectations MG-287 already tested",
  ["docs/round6/metric-relations.md generated table"],
  "Behaviour: every metric states what should happen to it under each transform before any test runs (C13-R1). "
  + B_MT + ".",
  "A metric lacks a declaration, or a declaration is changed after an E41 run without a deviation entry.",
  "Metric registry (src/analysis/metric_registry.cpp) and MG-287 results.",
  [("Who writes declarations?", "The feature agent from formula, units and scope; doubtful cases are `undeclared` "
    "with the doubt written down."),
   ("Freeze?", "The generated table's sha256 is part of the E41 entry; later edits need a deviation entry."),
   ("Overlap with R6-006?", "R6-006 holds construct and evidence status; this adds relation expectations, keyed by "
    "the same id and read by the metric cards (R6-147).")],
  "mg_core table (Qt-free) next to the registry; generation script writes the Markdown table with `python -I`.")

F(139, "Validity studio commands: metamorphic, levels and matrix", "W", [R + "137", R + "138", R + "061"], "T24",
  "build", "offline", ["C13-R1", "C03-R3", "C20-R2"], [],
  ["src/cli/studio_validity.cpp", "tests/r6/metamorphic/cli/"],
  "`midigenesis_ws studio validity metamorphic|levels|matrix` registered in the R6-061 command table (one command "
  "table, review finding 2; the file name follows the studio_*.cpp collection rule, finding 3): JSON in and out "
  "through the mg.studio.cli/1 envelope, outcomes mapped onto the R6-061 table with no command-specific codes "
  "(review finding 13): a completed check returns `result.outcome` pass|violations|incomplete and the ok code, a "
  "usage error the usage code, unreadable input the io code and unparsable input the parse code; `--seed`, "
  "`--cases`, `--relation`, `--component`, `--metrics`, batch mode through `studio run --script`, and a run manifest "
  "with binary sha256; `levels` and `matrix` emit per-piece and per-song metric tables for the Python construct "
  "statistics. Metric cards are not part of this feature: R6-147 adds `studio validity cards` in its own "
  "file, so the two features do not reference each other",
  ["cli.r6_validity_metamorphic", "cli.r6_validity_outcomes", "cli.r6_validity_batch"],
  "Each subcommand runs headless with fixed seeds and gives byte-identical JSON twice; the planted-bug build of "
  "R6-137 exits 0 with `outcome: violations` and the counterexample path; usage errors exit 2; no outbound connection "
  "is opened; tests named here pass",
  ["cli.r6_validity_metamorphic golden JSON", "docs/round6/contracts/validity-cli.md"],
  "Behaviour: every validity action an experiment uses is reachable from the one studio CLI with JSON in and out "
  "(C03-R3, C20-R2).",
  "Any E41, E43 or E44 step needs a test binary, GUI or non-studio command to run.",
  "R6-004 songs and generated scores.",
  [("Subcommand of what?", "`midigenesis_ws studio validity ...`, one row in the R6-061 registration table; the "
    "studio catalog lists it without an edit."),
   ("Output schema?", "`midigenesis.validity.v1` inside the studio envelope, documented in "
    "docs/round6/contracts/validity-cli.md."),
   ("Violations and exit codes?", "A completed run with violations exits 0 and says so in `result.outcome`; no "
    "command-specific exit codes."),
   ("Long runs?", "`--max-seconds` with `outcome: incomplete`, never a silent partial result.")],
  "Thin handler in mg_studio_cli over mg_core (Qt-free) following the R6-061 conventions; no Qt, no network.")

F(140, "Engine, analyzer and export metamorphic suite", "W", [R + "137"], "T24", "build", "offline",
  ["C03-R1", "C15-R4", "C16-R3", "C20-R2"], [],
  ["tests/r6/metamorphic/engines/", "tests/r6/metamorphic/analyzers/"],
  "ctest suites applying the R6-136 relations to components, not only metrics: key-relative engines are transposition-"
  "equivariant for the same seed (generate in D equals generate in C transposed) or are listed as not equivariant; "
  "REGISTER and range constraints still hold after transposition; analyzers (key estimate, chord labels, section "
  "boundaries, motif finder) are equivariant under transposition and time shift; SMF export and import are invariant "
  "under channel remap and track reorder up to the declared permutation; MGL respelling and section reorder compile "
  "to the declared result",
  ["core.r6_mt_engines", "core.r6_mt_analyzers", "core.r6_mt_export"],
  "Each engine and analyzer in the catalog has a recorded verdict per relation (holds / fails with counterexample / "
  "not declared); no verdict is missing; failing cases are recorded, not hidden, and the suite passes on the "
  "recorded list",
  ["tests/r6/metamorphic/engines/verdicts.json", "tests/r6/metamorphic/analyzers/verdicts.json"],
  "Behaviour: engines and analyzers carry measured relation verdicts, so rules held by construction are tested "
  "under transforms (C03-R1, C15-R4). " + B_MT + ".",
  "A component listed as equivariant has a counterexample, or a component has no verdict.",
  "Engine catalog fixtures and R6-004 songs; generated scores from R6-137.",
  [("Engine equivariance expected everywhere?", "No: engines may legitimately use key-dependent voicing tables; "
    "those are declared `not equivariant` with the reason, not counted as failures."),
   ("Velocity relation?", "Velocity scaling is covered as a known-change for expressive metrics (C16-R3); renderer "
    "effects are out of scope."),
   ("Failing verdict policy?", "Recorded in verdicts.json with the shrunk counterexample; a product fix is a "
    "separate bug, not part of this feature.")],
  "Tests only, against mg_core (Qt-free) through the R6-137 harness; core-only build runs them.")

F(141, "Deterministic brief paraphrase templates", "W", [R + "004"], "T24", "build", "offline",
  ["C01-R1", "C01-R3"], [],
  ["scripts/r6/validity/paraphrase.py", "tests/r6/metamorphic/briefs/"],
  "Generate paraphrases of the 24 R6-004 briefs with deterministic templates (no LLM): clause reorder, synonym "
  "tables for genre, mood and section words, number formats (\"120 bpm\", \"tempo 120\", \"one hundred twenty\"), key "
  "spellings (\"F sharp minor\", \"F#m\", \"Gb minor\"), metre forms (\"3/4\", \"three-four\", \"waltz time\"), "
  "length forms (bars vs minutes at the stated tempo), filler insertion and constraint order; each paraphrase keeps "
  "the brief's JSON sidecar targets and records the templates applied; a frozen set with a sha256 manifest",
  ["governance.r6_paraphrase_set", "governance.r6_paraphrase_targets"],
  "10 paraphrases per brief (240), byte-identical on regeneration; every paraphrase's sidecar targets equal the "
  "original's; no paraphrase drops or adds an explicit constraint (checked by a template-level audit)",
  ["tests/r6/metamorphic/briefs/manifest.json", "tests/r6/metamorphic/briefs/README.md"],
  "Behaviour: brief robustness is tested on meaning-preserving paraphrases produced without a model, so the "
  "relation `same explicit targets` holds by construction (C01-R3). " + B_MT + ".",
  "A paraphrase changes a target, or regeneration differs.",
  "R6-004 briefs and their JSON sidecars; template tables written for the project.",
  [("Why no LLM paraphrases?", "They are not reproducible and cost money; templates make the relation hold by "
    "construction."),
   ("How many templates per paraphrase?", "1 to 3, chosen by seed from the 20261203 family; the combination is "
    "recorded per file."),
   ("Locale?", "English only; numbers in words up to two hundred.")],
  "Python standard library with `python -I`; data under tests/r6/metamorphic/briefs/; no C++ or CMake beyond the "
  "governance ctest registration.")

F(142, "Brief-perturbation robustness harness on the plan path", "W",
  [R + "141", R + "032", R + "061", R + "063", R + "064"], "T24", "build", "offline",
  ["C01-R1", "C01-R3", "C03-R3"], [],
  ["scripts/r6/validity/brief_robustness.py", "tests/r6/metamorphic/plan_path/"],
  "Run original and paraphrased briefs through every plan path an experiment can reach headless, all through "
  "`midigenesis_ws studio song create --until plan` (R6-064): the offline prose parser (`compilePrompt` / "
  "`planFromConstraints`, src/ai/ai.cpp; default offline provider), the mock provider (`--provider mock:<script>`, "
  "R6-032) with authored replies, and replay (`--provider replay:<cassette>`, R6-063) over stored redacted Round 5 "
  "plan responses where a cassette binds the brief; compare the extracted "
  "explicit fields (tempo, metre, key, length, section count and names, genre) per pair and report field flips, "
  "silent defaults (a field filled by a fallback instead of the brief) and parse failures",
  ["cli.r6_brief_robustness", "governance.r6_brief_robustness_selftest"],
  "A planted parser defect (one template's tempo form ignored) is reported as a tempo flip on exactly the affected "
  "paraphrases; every run labels mock and replay results as `mock` or `replay`, never as model results; zero "
  "outbound connections",
  ["tests/r6/metamorphic/plan_path/selftest.json"],
  "Behaviour: the plan step's extraction of explicit brief targets is measured under meaning-preserving "
  "paraphrase, including silent defaults (C01-R1, C01-R3).",
  "A planted flip is missed, or a mock or replay result is reported without its label.",
  "R6-141 paraphrase set; stored redacted Round 5 responses (hash-listed, never resent).",
  [("Replay coverage?", "Only briefs with a stored response replay; the rest are `not replayable`, counted."),
   ("Live models?", "Optional extension (not part of pass; needs a new owner cap): the same harness against a pinned "
    "paid or local model."),
   ("Field comparison?", "Exact for tempo, metre and section count; key by pitch class and mode; length within one "
    "bar; genre by catalog id.")],
  "Python `python -I` driver (explicit sys.path insert for scripts/r6/) calling only `midigenesis_ws studio` "
  "commands (R6-061 table) with JSON in and out; mg_core untouched; no network.")

F(143, "E41 metamorphic census of metrics, engines and analyzers", "W",
  [R + "002", R + "004", R + "139", R + "140"], "T24", "experiment", "offline",
  ["C13-R1", "C20-R2", "C20-R3", "C03-R1", "C15-R4"], ["E41"],
  ["tests/r6/e41/", "docs/round6/results/E-41/"],
  "Run E41: every declared relation over every registered metric and catalog engine/analyzer on the frozen set plus "
  "generated cases, via `midigenesis_ws studio validity metamorphic`",
  ["research.r6_e41"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-41/result.md", "docs/round6/results/E-41/counterexamples/"],
  "See E41.", "See E41 null rule.", FIX + "; generated scores from R6-137 seeds.",
  [("Tolerance changes after seeing data?", "No; tolerances are frozen in the R6-138 table hashed into the entry."),
   ("Inapplicable cases?", "Counted per relation (e.g. transposition out of MIDI range), never treated as passes."),
   ("Violations found?", "Reported with shrunk counterexamples as the result; product fixes are separate bugs and never re-run into this entry.")],
  "Experiment via runner; CLI only.")

F(144, "E42 brief-perturbation robustness", "W", [R + "002", R + "142"], "T24", "experiment", "offline",
  ["C01-R1", "C01-R3", "C03-R3"], ["E42"],
  ["tests/r6/e42/", "docs/round6/results/E-42/"],
  "Run E42: 24 briefs x 10 paraphrases on the offline parser, mock and replay arms",
  ["research.r6_e42"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-42/result.md"],
  "See E42.", "See E42 null rule.", "R6-004 briefs and the R6-141 paraphrase set.",
  [("Paid or local arm?", "Optional extension (not part of pass; needs a new owner cap)."),
   ("Mock arm meaning?", "Pipeline check only (authored replies); never reported as model robustness."),
   ("Stored responses resent?", "Never; replay reads the redacted store offline and labels every result `replay`.")],
  "Experiment via runner; CLI only.")

# ---------------------------------------------------------------- X metric construct validity
F(145, "Graded construct planting classes in the one planted-fixture generator (frozen before metric changes)", "X",
  [R + "001", R + "004", R + "018"], "T25", "build", "offline",
  ["C13-R1", "C15-R3", "C17-R2", "C15-R2"], [],
  ["src/analysis/transform_suite_constructs.cpp", "tests/r6/metamorphic/levels/"],
  "Add construct planting classes to the single seeded planting library of R6-018 (src/analysis/transform_suite.cpp, "
  "one label schema; review lower-severity finding: one planted-fixture generator, reused rather than rebuilt) and "
  "generate labelled known groups and graded levels from the R6-004 songs, labels from construction: repetition level "
  "(0, 20, 40, 60, 80, 100% of bars replaced by repeats), loop vs form (one section looped vs the same material in an "
  "A-B-A' form), motif recurrence count (0..6 planted occurrences), and graded degradations (pitch-shuffle fraction, "
  "onset jitter in ticks, chord-mismatch fraction, register-collision count, velocity flattening, rhythmic density); "
  "the one-level `validity::degrade` of MG-287 becomes a preset of these classes rather than a second generator. The "
  "level set is generated once and its manifest sha256 is committed before any Round 6 feature changes metric code "
  "(review finding 8); the E43 and E44 entries freeze that hash and the runner refuses any other level set; the "
  "generator never reads or calls metric implementations (labels come from direct counts on the planted notes)",
  ["core.r6_construct_levels", "core.r6_construct_levels_labels", "governance.r6_construct_levels_frozen"],
  "Each level is reproducible from (song, construct, level, seed); the planted quantity measured directly on the "
  "output equals its label (e.g. 40% planted gives 40% repeated bars); level 0 is byte-identical to the input; the "
  "committed manifest hash matches a regeneration; the generator source includes no metric header (checked)",
  ["tests/r6/metamorphic/levels/manifest.json"],
  "Behaviour: sensitivity tests run on known groups and graded levels whose truth comes from construction by a "
  "frozen generator, not from a metric (C13-R1, C15-R3). " + B_YL + "; " + B_MTMM + ".",
  "A level's directly counted quantity differs from its label, the level set changes after metric code changed, or "
  "the generator reads a metric.",
  "R6-004 MGL songs; constructed variants only (no copied music).",
  [("Which constructs?", "Repetition, loop vs form, motif recurrence, pitch order, onset regularity, chord fit, "
    "register separation, dynamics, density; one planted quantity each."),
   ("Levels?", "6 graded levels per construct, 0 = untouched; 3 seeds per level."),
   ("Relation to R6-018 planted transforms?", "Same library and label schema; R6-018's classes label detector "
    "targets (motif variants), these classes label metric constructs; the seeded-edit and seeded-fault features add "
    "their classes to the same library where they plant faults."),
   ("Who may change the level set later?", "Nobody silently: a change needs a new manifest hash and a deviation "
    "entry in E43 and E44.")],
  "mg_core analysis module (Qt-free, no network): pure transforms over Composition added to the R6-018 library; "
  "reachable through `midigenesis_ws studio validity levels`.")

F(146, "Construct-validity statistics toolkit", "X", [R + "002", R + "121", R + "124"], "T25", "build", "offline",
  ["C13-R1", "C14-R1", "C13-R4"], [],
  ["scripts/r6/validity/construct_stats.py", "scripts/r6/validity/mtmm.py", "tests/r6/metamorphic/stats/"],
  "Standard-library statistics for construct validity built on the one package scripts/r6/stats/ (R6-002 resampling, "
  "Holm and Spearman, parity-checked against paired_stats.h by R6-002; R6-124 cluster bootstrap; review finding 5: no second Holm or bootstrap): known-groups AUC "
  "(Mann-Whitney) and Cliff's delta with song-cluster bootstrap CI; monotonicity (Spearman rho across levels with "
  "cluster bootstrap by song, isotonic violation count, dead-zone detection); multitrait-multimethod matrix (traits = "
  "declared constructs, methods = registry families) with mean convergent vs discriminant correlation and the "
  "Campbell-Fiske comparisons, computed on song-level values (seed and engine-family means per song); hierarchical "
  "clustering (average linkage on 1-|rho|) and the effective number of metrics (participation ratio of the Spearman "
  "correlation eigenvalues, Kaiser count, and cluster count at |rho| >= 0.8) with song-cluster bootstrap CI",
  ["governance.r6_construct_stats", "governance.r6_mtmm_stats"],
  "Every function matches hand-computed values on small tables in tests/r6/metamorphic/stats/; the Jacobi eigen "
  "solver reproduces known eigenvalues to 1e-9; a table of k identical metrics gives effective number 1 and k "
  "independent metrics give about k; no statistics function is defined twice across scripts/r6/ (checked)",
  ["tests/r6/metamorphic/stats/expected.json"],
  "Behaviour: construct validity and redundancy are computed by one tested, dependency-free toolkit on the shared "
  "statistics package (C13-R1, C14-R1). " + B_MTMM + ".",
  "Any statistic differs from its hand-computed value, or the toolkit re-implements a package function.",
  "Synthetic tables written for the tests.",
  [("Reuse R6-002 stats?", "Yes: resampling, Holm and Spearman come from the package scripts/r6/stats/ (there is no "
    "scripts/r6/stats.py module); this adds only AUC, Cliff's delta, Jacobi eigenvalues, clustering and the MTMM "
    "summaries."),
   ("Imports under `python -I`?", "The scripts insert scripts/r6/ into sys.path explicitly before `from stats import "
    "...`, because `-I` leaves the script directory out."),
   ("Unknown metric values?", "Pairwise deletion with the count per pair reported; a metric unknown on more than "
    "20% of songs is excluded from the matrix and listed."),
   ("Correlation type?", "Spearman throughout (metrics have mixed scales); Pearson reported only as a secondary."),
   ("Effective-number definition?", "Primary: participation ratio (sum lambda)^2 / sum lambda^2; the other two "
    "reported beside it.")],
  "Python standard library with `python -I`; no numpy; reads the JSON tables written by `midigenesis_ws studio "
  "validity`.")

F(147, "Metric documentation cards", "X", [R + "006", R + "138", R + "139", R + "061"], "T25", "build", "offline",
  ["C13-R1", "C13-R2", "C14-R1"], [],
  ["src/analysis/metric_cards.cpp", "src/cli/studio_validity_cards.cpp", "docs/round6/metric-cards/"],
  "One card per registered metric, generated from the registry (definition/formula, unit, scope, direction, unknown "
  "conditions, source), the R6-006 validity record (construct, evidence status, failure modes, `diagnostic, not "
  "quality`), the R6-138 relation declarations and, once present, the E41/E43/E44 results: relation verdicts, "
  "sensitivity and monotonicity verdicts with intervals, redundancy cluster and closest partners; each field says "
  "`untested` until a result file supports it; the card renders fields of the one per-metric record R6-006 adds to "
  "the registry rather than a separate metadata layer; this feature adds the `midigenesis_ws studio validity cards` "
  "subcommand in its own file (R6-139 has no cards verb, so the two features no longer reference each other) and "
  "links the card from the R6-006 catalog record",
  ["core.r6_metric_cards", "cli.r6_metric_cards"],
  "100% of registered metrics have a card; every non-`untested` verdict cites a result file and its entry hash; a "
  "card never states a quality reading; card JSON is byte-identical across two runs",
  ["docs/round6/metric-cards/index.md", "docs/round6/metric-cards/<metric-id>.md"],
  "Behaviour: each metric documents its definition, unit and validity status in one place, and the status changes "
  "only with a cited result (C13-R1). " + B_YL + ".",
  "A card claims a verdict without a cited result, or a registered metric has no card.",
  "Registry, R6-006 records, R6-138 table; E-41/43/44 results when present.",
  [("Duplicate of R6-006?", "No: R6-006 stores the record; cards render record plus relation and construct "
    "results and are the reader-facing view."),
   ("GUI?", "None in this feature; the R6-006 tooltip may link the card id."),
   ("Format?", "JSON (`midigenesis.metric-card.v1`) plus generated Markdown, one file per metric and an index.")],
  "mg_core analysis (Qt-free) assembles cards from registry and records; the studio subcommand lives in "
  "src/cli/studio_validity_cards.cpp (studio_*.cpp collection rule); Markdown written by the CLI, not by hand.")

F(148, "E43 known-groups and graded sensitivity of metrics to their constructs", "X",
  [R + "002", R + "145", R + "146", R + "139", R + "069"], "T25", "experiment", "offline",
  ["C13-R1", "C15-R2", "C15-R3", "C17-R2"], ["E43"],
  ["tests/r6/e43/", "docs/round6/results/E-43/"],
  "Run E43: every metric with a declared construct against its known groups and graded levels from the frozen R6-145 "
  "level set, through `midigenesis_ws studio validity levels` and `studio analyze --all`; unit of analysis = song (24)",
  ["research.r6_e43"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-43/result.md"],
  "See E43.", "See E43 null rule.", "R6-145 levels built from the R6-004 songs.",
  [("Construct-metric mapping?", "Frozen from R6-006 constructs before the run; a metric without a construct is "
    "`undetermined`, not failed."),
   ("Loop vs form?", "Reported as its own known-groups contrast for every repetition metric (C15-R3)."),
   ("Listening?", "None; verdicts are about constructed quantities, metrics stay diagnostics."),
   ("Construct validity?", "No: E43 is a sensitivity check (a metric responds to its own construct as constructed); "
    "the result says so and names the limit that levels and labels are agent-written from definitions.")],
  "Experiment via runner; studio CLI only.")

F(149, "E44 multitrait-multimethod matrix and effective number of metrics", "X",
  [R + "002", R + "145", R + "146", R + "139", R + "069"], "T25", "experiment", "offline",
  ["C13-R1", "C13-R4", "C14-R1", "C14-R2"], ["E44"],
  ["tests/r6/e44/", "docs/round6/results/E-44/"],
  "Run E44: Spearman matrix over all registered metrics on the untouched corpus (24 songs x 5 seeds x 4 engine "
  "families, aggregated to song level; unit = song), MTMM summaries, clustering and the effective number with "
  "song-cluster bootstrap CI; planted-level matrices reported separately as a secondary",
  ["research.r6_e44"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-44/result.md", "docs/round6/results/E-44/matrix.json"],
  "See E44.", "See E44 null rule.", "R6-004 songs x 5 seeds x engine families (untouched; primary); R6-145 levels "
  "(frozen hash; secondary only).",
  [("Corpus for the primary?", "Untouched songs only, so the planted degradations (which are the declared traits) "
    "cannot build convergence in; planted levels give a separate secondary matrix."),
   ("Why song level?", "The 120 realisations per song are not independent; inference uses 24 songs with "
    "song-cluster resampling, and the result states that 24 songs bound the precision."),
   ("Relation to E09?", "E09 gives seed variance per metric; E44 reports whether redundancy holds within seeds as a "
    "secondary."),
   ("Metrics unknown too often?", "Excluded above 20% unknown and listed by id; never imputed.")],
  "Experiment via runner; studio CLI only.")

F(150, "Validity results into metric cards and paper tables", "X",
  [R + "143", R + "148", R + "149", R + "147", R + "058"], "T25", "research-only", "offline",
  ["C13-R1", "C13-R2", "C14-R1"], [],
  ["scripts/r6/validity/cards_from_results.py", "docs/round6/validity-summary.md"],
  "Fold E41, E43 and E44 results into the metric cards and the paper's metric tables through the R6-058 evidence "
  "bridge: per-metric relation, known-groups and monotonicity verdicts, redundancy clusters and the effective "
  "number; a summary page lists failing, redundant and undetermined metrics with their result files",
  ["governance.r6_validity_cards_cite_results", "docs.r6_validity_summary"],
  "Every card verdict cites a result file whose sha256 matches the R6-058 bridge; metrics without results stay "
  "`untested`; the summary's counts equal the cards' counts",
  ["docs/round6/validity-summary.md", "regenerated docs/round6/metric-cards/"],
  "Behaviour: validity results reach the cards and the paper automatically, including failures and nulls (C13-R1).",
  "A card or paper table shows a verdict not backed by a result file.",
  "E-41, E-43, E-44 result files.",
  [("Edit cards by hand?", "Never; regenerate from results."),
   ("Paper wording?", "The bridge supplies numbers; wording changes go through the research session."),
   ("Contrary results?", "Shown on the card and in the summary with the same prominence as passes.")],
  "Governance-only: Python under scripts/r6/validity/ with `python -I`, no C++ or CMake.")

# ---------------------------------------------------------------- experiments
X(41, "Metamorphic census of metrics, engines and analyzers",
  "Do registered metrics, catalog engines and analyzers obey their declared metamorphic relations (" + RELS + ")?",
  ["C13-R1", "C20-R2", "C20-R3", "C03-R1", "C15-R4"], ["R6-143"],
  "Relations from R6-136 with expectations frozen in the R6-138 table (sha256 in this entry). Arms: identity "
  "transform (no-change baseline, must give 0 violations); each declared relation; a negative control relation "
  "(random pitch remap declared `invariant` for a pitch-order metric) that must be flagged. Components: every "
  "registered metric, every catalog engine and the analyzers listed in R6-140.",
  "24 R6-004 songs x 3 seeds x every applicable relation instance, plus 1,000 generated cases per relation and "
  "component class (R6-137). Unit = metric-relation pair. With 72 frozen pieces, a pair with no violation bounds its "
  "violation rate below about 0.04 (rule of three); with the generated cases below 0.003.",
  "Share of metric-relation pairs with declared `invariant` or `equivariant` expectation that hold on all cases, with "
  "Wilson 95% interval.",
  "Per relation and per family violation counts; engine and analyzer verdicts; shrunk counterexample size; "
  "inapplicable-case counts; negative-control detection.",
  "Census with Wilson intervals per relation family; no inferential test between relations. Every violation is "
  "shrunk (R6-137) and listed with seed and counterexample. Holm is not needed (no family of hypothesis tests).",
  "Fixed case counts; no early stop; `--max-seconds` exhaustion is reported as incomplete, never as a pass.",
  "offline",
  "Any declared-invariant or declared-equivariant pair with a reproducible counterexample, or the negative control "
  "not flagged (the harness then cannot detect violations and the run is void).",
  "C13/C20 may say every metric and engine was checked against the named relations, with counts and the detectable "
  "rate.",
  "No violations at this n: reported with the rule-of-three bound; the claim states what was and was not covered.",
  "Violating metrics and engines are named in the paper and marked `relation failed` on their cards; C13-R1 and "
  "C20-R2 are narrowed to the components that hold.")

X(42, "Brief-perturbation robustness of the plan path",
  "Does the plan path extract the same explicit targets from meaning-preserving paraphrases of a brief?",
  ["C01-R1", "C01-R3", "C03-R3"], ["R6-144"],
  "Arms: offline prose parser (`compilePrompt`/`planFromConstraints`); mock provider with authored replies "
  "(pipeline check, labelled `mock`); replay arm over stored redacted Round 5 responses (labelled `replay`), gated on "
  "the E33 census: only briefs whose plan response the census binds are replayed, the rest are `not estimable: no "
  "stored responses for this arm`. "
  "Baseline: original brief vs itself (identity, must agree 100%). Ablation: paraphrases using one template class "
  "at a time (number form, key spelling, metre form, clause order, synonyms, filler) to locate sensitivity.",
  "24 briefs x 10 paraphrases = 240 pairs per arm; unit = brief (mean agreement over its paraphrases). Wilson "
  "half-width about 0.02 at agreement 0.95 over 240 pairs; brief-cluster bootstrap for the primary.",
  "Offline-parser explicit-field agreement rate (tempo, metre, key, length, section count all equal to the "
  "original's), brief-cluster bootstrap 95% CI.",
  "Per-field agreement; silent-default rate (field filled by fallback rather than the brief); per-template-class "
  "agreement; mock and replay arm agreement (pipeline checks); parse-failure rate.",
  "Percentile brief-cluster bootstrap (10,000 resamples, seed 20261203) for the primary; Wilson intervals per field; "
  "template classes compared descriptively with Holm across classes for any test against the 0.90 threshold.",
  "Fixed n; no interim looks.", "offline",
  "Offline-parser agreement below 0.90 (upper CI bound below 0.90) or any field with agreement below 0.90.",
  "C01-R3 may say the offline plan step extracts explicit targets robustly under the tested paraphrase classes.",
  "Agreement not distinguishable from 0.90: reported with the interval; claim limited to the template classes "
  "that held.",
  "The plan step drops or alters targets under paraphrase: the failing classes and silent defaults are named, "
  "C01-R1/C01-R3 narrowed and a parser bug filed.",
  seeds="Seeds from the 20261203 family listed in the R6-141 manifest; binaries pinned by sha256 with compiler full "
        "version and flags (R6-003); paraphrase set and stored-response set pinned by manifest hash; entry hash checked "
        "by the R6-002 runner. Mock arm (R6-032, 0 USD) and replay only; recorded responses are never resent; no "
        "silent provider fallback or switch. Optional extension (not part of pass; needs a new owner cap): a pinned "
        "paid or local model arm.")

X(43, "Known-groups and graded sensitivity of metrics to their constructs",
  "Does each metric with a declared construct respond to its own construct as constructed: does it separate "
  "constructed known groups in the declared direction and respond monotonically to graded planted levels? (A "
  "sensitivity check, not a construct-validity claim.)",
  ["C13-R1", "C15-R2", "C15-R3", "C17-R2"], ["R6-148"],
  "Known groups and 6 graded levels per construct from R6-145 (repetition, loop vs form, motif recurrence, pitch "
  "order, onset regularity, chord fit, register separation, dynamics, density), generated by the one frozen planting "
  "library whose level-set manifest hash was committed before any Round 6 metric code changed (hash in this entry; "
  "the runner refuses another set). Construct-to-metric map and expected direction frozen from R6-006 before the run. Baselines: level 0 (untouched); shuffled level labels (permutation "
  "null). Controls: a constant metric and a seeded random metric that must fail.",
  "24 songs x 6 levels x 3 seeds per construct; unit of analysis = song (24; seed mean per song and level), never the "
  "piece. Known-groups AUC Wilson-type half-width about 0.08 at AUC 0.8 with 24 vs 24 songs; monotonicity with 6 "
  "levels x 24 songs. Limits: levels, labels and the construct map are agent-written from metric definitions, so a "
  "pass shows sensitivity to the constructed quantity only.",
  "Per metric with a declared construct: monotonicity verdict = median per-song Spearman rho between planted level "
  "and metric value >= 0.8 with song-bootstrap CI lower bound > 0, in the declared direction.",
  "Known-groups AUC and Cliff's delta (level 0 vs level 5; loop vs form); dead zones; isotonic violations; leakage "
  "onto non-target constructs (rho of the metric with other constructs' levels); control metrics' verdicts.",
  "Song-cluster percentile bootstrap (10,000, seed 20261203); permutation test against shuffled levels; Holm across "
  "metrics within each construct at alpha 0.05; verdicts `holds`, `fails`, `undetermined` (CI spans the threshold).",
  "Fixed n; no interim looks.", "offline",
  "A metric fails its own construct (rho < 0.8 or wrong direction, or known-groups AUC CI includes 0.5), or a "
  "control metric passes (the test is void).",
  "C13-R1 may report that each metric with a declared construct responds to that construct as constructed (a "
  "sensitivity check, with intervals over 24 songs), not that it is construct-valid; C15-R3 may name the repetition "
  "metrics that separate constructed loops from form.",
  "Metrics marked `undetermined` on their cards; the paper says construct capture is unshown for them.",
  "Failing metrics are named, their cards say `construct failed`, and the paper stops using them as evidence for "
  "that construct.")

X(44, "Multitrait-multimethod matrix and effective number of metrics",
  "Do metrics of the same construct correlate more with each other than with metrics of other constructs, and how "
  "many distinct dimensions do the >=100 registered metrics measure?",
  ["C13-R1", "C13-R4", "C14-R1", "C14-R2"], ["R6-149"],
  "Spearman correlation matrix over all registered metrics on the untouched corpus only (R6-004 songs x 5 seeds x 4 "
  "engine families, aggregated to one value per song and metric); planted R6-145 levels are excluded from the primary "
  "because they are the declared traits and would build convergence in by construction, and are reported as a "
  "separate secondary matrix. Traits = declared constructs (R6-006); methods = registry families. Baselines: matrix of the same metrics on column-shuffled data (null for the effective number); a "
  "duplicated-metric control (one metric entered twice must cluster at |rho| = 1).",
  "Unit of analysis = song: 24 songs (each the mean over 5 seeds x 4 engine families = 20 realisations), song-cluster "
  "resampling for every interval; the 480 realisations are not counted as independent. Secondary: the planted-level "
  "matrix (24 x 9 constructs x 6 levels) analysed separately, also clustered by song. Limits: with 24 songs and about "
  "110 metrics the matrix is rank-deficient (at most 23 non-zero eigenvalues), so the effective number is bounded by "
  "23 and is reported with that bound; the bootstrap CI half-width is reported as achieved, not promised.",
  "Effective number of metrics (participation ratio of the Spearman matrix eigenvalues) with song-cluster "
  "bootstrap 95% CI.",
  "Mean convergent (same trait, different method) vs mean discriminant (different trait) |rho| and the Campbell-"
  "Fiske comparisons; Kaiser count; cluster count at |rho| >= 0.8 with membership; redundancy partners per metric; "
  "within-seed stability of clusters (cross-reference E09).",
  "Song-cluster percentile bootstrap (10,000, seed 20261203, R6-124 routine) for the effective number and convergent "
  "minus discriminant difference on the untouched song-level matrix; permutation null for the effective number from "
  "column shuffles; descriptive cluster report; the planted-level secondary is reported beside it, never pooled.",
  "Fixed corpus; no interim looks.", "offline",
  "Convergent minus discriminant |rho| CI includes 0 or is negative, or the duplicated-metric control does not "
  "cluster (the analysis is void).",
  "C13 may state the effective number beside the metric count and cite convergent > discriminant; C14 may use the "
  "matrix as the per-pair conflict reference.",
  "Construct structure not shown: the paper reports the metric count with the effective number and drops any "
  "implied coverage of distinct constructs.",
  "Constructs do not converge: the construct labels of R6-006 are revised, redundant metrics are named and the "
  "paper's metric count is replaced by the effective number.")
