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
Bhagat, Hovy 2013 "What Is a Paraphrase?", Computational Linguistics 39(3):463-472, doi:10.1162/coli_a_00166
  (verified via the Crossref API 2026-12-03; the paraphrase typology the R6-141 templates are drawn from)

Extends, does not duplicate: R6-006 (per-metric validity record, src/analysis/metric_validity.cpp and
metric_catalog.cpp), the MG-287 validity study already in metric_validity.cpp (tempo/velocity invariance, one-level
pitch-shuffle known groups, gaming probe), E09 (seed variance, ICC) and E10 (composite exploitation). This block adds
the relation library, shrinking, graded planted levels, a descriptive estimate of the effective number of metrics,
redundancy clustering and the card fields that carry every result.
Rework 2026-12-03 (lead decisions D2, D4): E42 is narrowed to strictly meaning-preserving paraphrase classes on the
offline parser (no replay arm: the cassette stack is cut); E44 drops the multitrait-multimethod framing and estimates
the effective number descriptively on >=400 realisations. Review 3 (F2, F4): E41 and E42 carry weight check (pass/fail
against a frozen threshold), E44 weight census (descriptive), E43 weight contrast with one aggregate primary on the
sealed holdout songs in family C13-R1 (per-metric verdicts are exploratory secondaries); the former red-team cases RT-C15-2 (self-calibrated bands accept graded degradations)
and RT-C16-1 (cross-part metrics vs shuffled pairings) are registered secondaries of E43. All paths under src/analysis/metamorphic*, src/analysis/transform_suite_
constructs.cpp, src/cli/studio_validity*.cpp, tests/r6/metamorphic/ and scripts/experiments/validity.py are new files; relation
declarations and card result fields extend the one MetricCard struct in include/midigenesis/analysis/metric_registry.h
(R6-006), and the one card command is R6-199's `studio metrics card` (review finding N11: no metric_cards.h, no
`studio validity cards`).
Review fixes: one command table (finding 2: `midigenesis_ws studio validity <verb>`, files src/cli/studio_validity*.cpp
under the studio_*.cpp collection rule, finding 3); one exit-code table (finding 13: verdicts in `result.outcome`);
one statistics package (finding 5: scripts/experiments/stats.py from R6-002, R6-121 and R6-124); one planted-fixture generator
(R6-145 adds construct classes to the R6-018 planting library); E43 is a sensitivity check and E44 is descriptive,
clustered by source song or prompt, on untouched realisations with planted levels reported separately (finding 8); R6-139 and R6-147 no
longer reference each other (finding 7), and cards render through R6-199 (finding N11).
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
   "deterministic, strictly meaning-preserving paraphrases of a brief (E41, E42). " + B_MT + ".",
   "Any component whose declared relation is violated beyond its stated tolerance on the frozen set (E41), or explicit-"
   "field agreement under paraphrase below 0.90 for any field (E42); both are checks (weight check) that move no "
   "claim reason.",
   "Identity transform (same input twice) as the no-change baseline; an undeclared random relation as a negative "
   "control that must be flagged; original brief vs paraphrase on the offline parser (the mock provider only as a "
   "labelled pipeline check).",
   OFF,
   "No oracle says what a correct metric value or plan is, but relations between runs can be checked without one; "
   "MG-287 covered only tempo and velocity on 5 metrics. Shrunk counterexamples turn a failure into a located bug.",
   "Support: C13/C20 may say the registry and engines were checked against named relations with counts. Null: "
   "relations reported as checked at this n with no violations found and the detectable rate stated. Contrary: each "
   "violating metric or engine is named, its card says `relation failed`, and the claim is narrowed.")

th("T25", "C13-R1, C13-R2, C13-R4, C14-R1, C14-R2, C15-R2, C15-R3, C17-R2",
   "Metrics respond in the declared direction and monotonically to their own construct as constructed by a frozen "
   "generator that never reads a metric and whose level set is frozen by hash (E43, a sensitivity check, not construct validity), and on the "
   "untouched realisations the >=100 registered metrics reduce to a stated effective number of dimensions, estimated "
   "descriptively with a cluster-bootstrap interval (E44). " + B_YL + ".",
   "On the sealed holdout songs the construct-declared metrics, taken together, do not reach mean signed Spearman "
   "rho 0.8 against their planted levels (E43 aggregate primary, family C13-R1); per-metric failures are named as "
   "exploratory secondaries; E44 is descriptive and has no falsifier beyond its void conditions.",
   "Planted level 0 (untouched) as baseline; shuffled level labels as permutation null; a constant and a random "
   "metric as known-bad controls; column-shuffled data as the null for the effective number.",
   OFF,
   "C13 says construct capture must be checked per metric, and only 5 of about 110 have been; the paper counts "
   "metrics without saying how many measure distinct things. Limits stated up front: planted levels and construct "
   "labels are written by agents from definitions, so E43 shows sensitivity to constructed quantities only, and E44 "
   "describes correlation structure without construct labels (self-declared constructs are not validated by it).",
   "Support: C13-R1 cites the aggregate holdout sensitivity (E43, the only entry here that can move a reason) and "
   "describes per-metric known-groups, monotonicity and the effective number with intervals. Null: metrics "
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
  ["core.r6_metamorphic_transforms log", "docs/lab/engineering/rounds/round6/contracts/metamorphic-relations.md"],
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
  "Architecture: a Qt-free mg_core analysis module (metamorphic_harness.h/.cpp) with a seeded score generator "
  "(splitmix64 per case, no wall-clock dependence), a relation runner and an integrated shrinker that writes "
  "minimal counterexamples through the existing SMF and MGL writers. Qt-free boundary: mg_core only, no Qt or "
  "network include. Tests: core.r6_property_harness, core.r6_property_shrink and core.r6_property_planted_bug run "
  "in the core-only preset; a planted bug must be found and shrunk to a stated minimal size.")

F(138, "Relation declarations for every registered metric", "W", [R + "136", R + "006"], "T24", "build", "offline",
  ["C13-R1"], [],
  ["include/midigenesis/analysis/metric_registry.h", "src/analysis/metric_registry.cpp",
   "src/analysis/metric_relations_data.cpp"],
  "Extend the one MetricCard struct of R6-006 (include/midigenesis/analysis/metric_registry.h; no separate "
  "metric_cards.h, review finding N11) with a relation-expectation field and fill it from a data file "
  "(src/analysis/metric_relations_data.cpp, one row per metric and relation): for each registered metric (about 110) declare its expected behaviour under each relation of R6-136 "
  "(invariant / equivariant with map / known-change with direction / undeclared) with a one-line reason derived from "
  "the metric's formula, units and scope in the registry; `undeclared` is allowed and counted, never guessed",
  ["core.r6_metric_relation_declarations"],
  "Every registry id has a declaration row for every relation (count equals registry size x relation count); a "
  "declaration referencing an unknown id fails; at least the 5 MG-287 metrics carry the tempo and velocity "
  "expectations MG-287 already tested",
  ["docs/lab/engineering/rounds/round6/metric-relations.md generated table"],
  "Behaviour: every metric states what should happen to it under each transform before any test runs (C13-R1). "
  + B_MT + ".",
  "A metric lacks a declaration, or a declaration is changed after an E41 run without a deviation entry.",
  "Metric registry (src/analysis/metric_registry.cpp) and MG-287 results.",
  [("Who writes declarations?", "The feature agent from formula, units and scope; doubtful cases are `undeclared` "
    "with the doubt written down."),
   ("Freeze?", "The generated table's sha256 is part of the E41 entry; later edits need a deviation entry."),
   ("Overlap with R6-006?", "R6-006 holds construct and evidence status; this adds relation expectations, keyed by "
    "the same id, as a field of the same MetricCard struct, shown by the one card command `studio metrics card`.")],
  "Architecture: a relation-expectation field on the R6-006 MetricCard struct plus one data translation unit "
  "(src/analysis/metric_relations_data.cpp) in mg_core, keyed by registry id; no new header and no second metadata "
  "table. Qt-free boundary: mg_core only, no Qt or network include. Tests: core.r6_metric_relation_declarations runs "
  "in the core-only preset and checks the row count, unknown ids and the MG-287 rows; a `python -I` script "
  "regenerates docs/lab/engineering/rounds/round6/metric-relations.md from `studio metrics card --all --json` and a governance check fails "
  "when it is stale.")

F(139, "Validity studio commands: metamorphic, levels and matrix", "W", [R + "137", R + "138", R + "145", R + "061"],
  "T24",
  "build", "offline", ["C13-R1", "C03-R3", "C20-R2"], [],
  ["src/cli/studio_validity.cpp", "tests/r6/metamorphic/cli/"],
  "`midigenesis_ws studio validity metamorphic|levels|matrix` registered in the R6-061 command table (one command "
  "table, review finding 2; the file name follows the studio_*.cpp collection rule, finding 3): JSON in and out "
  "through the mg.studio.cli/1 envelope, outcomes mapped onto the R6-061 table with no command-specific codes "
  "(review finding 13): a completed check returns `result.outcome` pass|violations|incomplete and the ok code, a "
  "usage error the usage code, unreadable input the io code and unparsable input the parse code; `--seed`, "
  "`--cases`, `--relation`, `--component`, `--metrics`, batch mode through `studio run --script`, and a run manifest "
  "with the build identity (source commit, preset, compiler full version; binary sha256 informational); `levels` and `matrix` emit per-piece and per-song metric tables for the Python construct "
  "statistics. Metric cards are not part of this feature: they are shown by the one card command `studio metrics card` "
  "(the one card command), which R6-147 extends with result fields, so R6-139 and R6-147 do not reference each other",
  ["cli.r6_validity_metamorphic", "cli.r6_validity_outcomes", "cli.r6_validity_batch"],
  "Each subcommand runs headless with fixed seeds and gives byte-identical JSON twice; the planted-bug build of "
  "R6-137 exits 0 with `outcome: violations` and the counterexample path; usage errors exit 2; no outbound connection "
  "is opened; tests named here pass",
  ["cli.r6_validity_metamorphic golden JSON", "docs/lab/engineering/rounds/round6/contracts/validity-cli.md"],
  "Behaviour: every validity action an experiment uses is reachable from the one studio CLI with JSON in and out "
  "(C03-R3, C20-R2).",
  "Any E41, E43 or E44 step needs a test binary, GUI or non-studio command to run.",
  "R6-004 songs and generated scores.",
  [("Subcommand of what?", "`midigenesis_ws studio validity ...`, one row in the R6-061 registration table; the "
    "studio catalog lists it without an edit."),
   ("Output schema?", "`midigenesis.validity.v1` inside the studio envelope, documented in "
    "docs/lab/engineering/rounds/round6/contracts/validity-cli.md."),
   ("Violations and exit codes?", "A completed run with violations exits 0 and says so in `result.outcome`; no "
    "command-specific exit codes."),
   ("Long runs?", "`--max-seconds` with `outcome: incomplete`, never a silent partial result.")],
  "Architecture: one handler file src/cli/studio_validity.cpp in mg_studio_cli registers `studio validity "
  "metamorphic|levels|matrix` in the R6-061 table and calls the Qt-free R6-137 harness, the R6-145 level generator "
  "and the registry; outcomes go to `result.outcome` under the one exit-code table. Qt-free boundary: "
  "mg_studio_cli links only mg_core and mg_mcp, no Qt and no network. Tests: cli.r6_validity_metamorphic (golden "
  "JSON, byte-identical twice), cli.r6_validity_outcomes (planted bug gives exit 0 with `violations`) and "
  "cli.r6_validity_batch.")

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
  "Architecture: ctest suites under tests/r6/metamorphic/engines/ and analyzers/ apply the R6-136 relations to "
  "engines, analyzers and SMF/MGL export through the R6-137 harness and write verdicts.json per component. Qt-free "
  "boundary: tests only against mg_core, no product source change, so the core-only build runs them. Tests: "
  "core.r6_mt_engines, core.r6_mt_analyzers and core.r6_mt_export pass on the recorded verdict list and fail on "
  "any missing verdict.")

F(141, "Deterministic brief paraphrase templates", "W", [R + "004"], "T24", "build", "offline",
  ["C01-R1", "C01-R3"], [],
  ["scripts/experiments/validity.py", "tests/r6/metamorphic/briefs/"],
  "Generate paraphrases of the 24 R6-004 briefs with deterministic templates (no LLM) whose classes are taken from a "
  "published paraphrase typology, not enumerated ad hoc: the quasi-paraphrase classes of Bhagat and Hovy 2013 "
  "(Computational Linguistics 39(3), doi:10.1162/coli_a_00166). Only meaning-preserving classes that cannot change an "
  "explicit target are used (narrowed by lead decision D4 to strictly meaning-preserving classes), each template tagged "
  "with its class: synonym substitution (genre, mood and section words; key spellings \"F sharp minor\", \"F#m\"; "
  "metre \"3/4\", \"three-four\"), function-word variation and filler insertion, change of voice, verb/noun "
  "conversion, clause and constraint reorder, and numeral spelling (\"120 bpm\", \"tempo 120\", \"one hundred "
  "twenty\"); classes that can drop, change or blur a target, or need inference to recover it (repetition/ellipsis, "
  "unit conversion such as bars vs minutes, antonym, general/specific, approximate numbers, metaphor, external "
  "knowledge such as \"waltz time\") are excluded and listed with the reason in the README. Each paraphrase keeps the brief's JSON sidecar targets and records the templates and classes applied. "
  "Freeze before the parser is read: the template tables are written from the typology and the R6-004 sidecar fields "
  "only (the feature brief excludes src/ai/ and every parser source), and the set's sha256 manifest is committed by "
  "this feature, which precedes R6-142, the first feature that runs the parser; E42 freezes that hash",
  ["governance.r6_paraphrase_set", "governance.r6_paraphrase_targets", "governance.r6_paraphrase_typology"],
  "10 paraphrases per brief (240), byte-identical on regeneration; every paraphrase's sidecar targets equal the "
  "original's; no paraphrase drops or adds an explicit constraint (checked by a template-level audit); every template "
  "carries exactly one Bhagat-Hovy class tag from the frozen class list and the README lists every excluded class "
  "with its reason (governance.r6_paraphrase_typology); the manifest hash is committed before any feature that "
  "invokes the parser merges",
  ["tests/r6/metamorphic/briefs/manifest.json", "tests/r6/metamorphic/briefs/README.md"],
  "Behaviour: brief robustness is tested on meaning-preserving paraphrases produced without a model, so the "
  "relation `same explicit targets` holds by construction, and whose classes come from a published typology rather "
  "than from the parser's known forms (C01-R3). " + B_MT + "; Bhagat & Hovy 2013, doi:10.1162/coli_a_00166.",
  "A paraphrase changes a target, a template has no typology class, or regeneration differs.",
  "R6-004 briefs and their JSON sidecars; template tables derived from the Bhagat-Hovy class list.",
  [("Why no LLM paraphrases?", "They are not reproducible and cost money; templates make the relation hold by "
    "construction."),
   ("How many templates per paraphrase?", "1 to 3, chosen by seed from the 20261203 family; the combination is "
    "recorded per file."),
   ("Locale?", "English only; numbers in words up to two hundred."),
   ("Why a published typology?", "Templates written by someone who has read the parser would test the forms the "
    "parser already handles; drawing the classes from Bhagat and Hovy 2013 and freezing them before the parser is "
    "read keeps the paraphrases independent of the implementation (review finding 8).")],
  "Architecture: a `python -I` standard-library generator (scripts/experiments/validity.py) applies template "
  "tables tagged with Bhagat-Hovy paraphrase classes to the R6-004 briefs and writes 240 paraphrases with a sha256 "
  "manifest under tests/r6/metamorphic/briefs/. Qt-free boundary: no C++ or CMake beyond the governance ctest "
  "registration, and the feature reads no parser source. Tests: governance.r6_paraphrase_set (byte-identical "
  "regeneration), governance.r6_paraphrase_targets (sidecar targets equal) and governance.r6_paraphrase_typology "
  "(one class tag per template, excluded classes listed).")

F(142, "Brief-perturbation robustness harness on the plan path", "W",
  [R + "141", R + "032", R + "061", R + "063", R + "064"], "T24", "build", "offline",
  ["C01-R1", "C01-R3", "C03-R3"], [],
  ["scripts/experiments/validity.py", "tests/r6/metamorphic/plan_path/"],
  "Run original and paraphrased briefs through every plan path an experiment can reach headless, all through "
  "`midigenesis_ws studio song create --until plan` (R6-064): the offline prose parser (`compilePrompt` / "
  "`planFromConstraints`, src/ai/ai.cpp; default offline provider) as the measured path, and the mock provider "
  "(`--provider mock:<script>`, R6-032) with authored replies as a labelled pipeline check only (no replay arm: no "
  "stored plan responses exist for the R6-004 briefs, lead decision D4); compare the extracted "
  "explicit fields (tempo, metre, key, length, section count and names, genre) per pair and report field flips, "
  "silent defaults (a field filled by a fallback instead of the brief) and parse failures",
  ["cli.r6_brief_robustness", "governance.r6_brief_robustness_selftest"],
  "A planted parser defect (one template's tempo form ignored) is reported as a tempo flip on exactly the affected "
  "paraphrases; every run labels mock results as `mock`, never as model results; zero "
  "outbound connections",
  ["tests/r6/metamorphic/plan_path/selftest.json"],
  "Behaviour: the plan step's extraction of explicit brief targets is measured under meaning-preserving "
  "paraphrase, including silent defaults (C01-R1, C01-R3).",
  "A planted flip is missed, or a mock result is reported without its label.",
  "R6-141 paraphrase set; R6-032 authored mock replies.",
  [("Replay arm?", "None: no stored plan responses exist for these briefs; recorded LLM plans are studied by the A10 "
    "block on their own prompts."),
   ("Live models?", "Optional extension (not part of pass; needs a new owner cap): the same harness against a pinned "
    "paid or local model."),
   ("Field comparison?", "Exact for tempo, metre and section count; key by pitch class and mode; length within one "
    "bar; genre by catalog id.")],
  "Architecture: a `python -I` driver (scripts/experiments/validity.py, explicit sys.path insert for "
  "scripts/experiments/) sends each original and paraphrased brief through `midigenesis_ws studio song create --until plan` "
  "on the offline and mock providers and compares the extracted fields. Qt-free boundary: only studio "
  "commands from the R6-061 table with JSON in and out; mg_core untouched, no network. Tests: "
  "governance.r6_brief_robustness_selftest plants a parser defect and must report exactly the affected flips; "
  "cli.r6_brief_robustness checks the label `mock` on every mock result.")

F(143, "E41 metamorphic census of metrics, engines and analyzers", "W",
  [R + "002", R + "004", R + "139", R + "140"], "T24", "experiment", "offline",
  ["C13-R1", "C20-R2", "C20-R3", "C03-R1", "C15-R4"], ["E41"],
  ["tests/r6/e41/", "docs/lab/engineering/rounds/round6/results/E-41/"],
  "Run E41: every declared relation over every registered metric and catalog engine/analyzer on the frozen set plus "
  "generated cases, via `midigenesis_ws studio validity metamorphic`",
  ["research.r6_e41"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-41/result.md", "docs/lab/engineering/rounds/round6/results/E-41/counterexamples/"],
  "See E41.", "See E41 null rule.", FIX + "; generated scores from R6-137 seeds.",
  [("Tolerance changes after seeing data?", "No; tolerances are frozen in the R6-138 table hashed into the entry."),
   ("Inapplicable cases?", "Counted per relation (e.g. transposition out of MIDI range), never treated as passes."),
   ("Violations found?", "Reported with shrunk counterexamples as the result; product fixes are separate bugs and never re-run into this entry.")],
  "Architecture: the R6-002 runner reads the frozen entry E41 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out (`studio validity metamorphic`) with the frozen "
  "R6-138 declarations; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e41/ and "
  "writes results to docs/lab/engineering/rounds/round6/results/E-41/ with manifest, attempts and deviations. Qt-free boundary: no "
  "product source, CMake or link change; the scripts insert scripts/experiments/ into sys.path explicitly and import the "
  "one stats package, and every product action goes through the shipped Release binaries named in the manifest. "
  "Tests: research.r6_e41 first runs the runner self-check and a dry run on a two-unit subset with the mock "
  "provider (manifest complete, outcome field present), then the full registered run; the identity transform must "
  "give 0 violations and the negative-control relation must be flagged.")

F(144, "E42 brief-paraphrase robustness of the offline parser", "W", [R + "002", R + "142"], "T24", "experiment", "offline",
  ["C01-R1", "C01-R3", "C03-R3"], ["E42"],
  ["tests/r6/e42/", "docs/lab/engineering/rounds/round6/results/E-42/"],
  "Run E42: 24 briefs x 10 strictly meaning-preserving paraphrases on the offline parser (the measured path); the mock "
  "arm runs only as a labelled pipeline check",
  ["research.r6_e42"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-42/result.md"],
  "See E42.", "See E42 null rule.", "R6-004 briefs and the R6-141 paraphrase set.",
  [("Paid or local arm?", "Optional extension (not part of pass; needs a new owner cap)."),
   ("Mock arm meaning?", "Pipeline check only (authored replies); never reported as model robustness."),
   ("Why parser only?", "The parser is the no-LLM baseline the A10 block compares LLM plans with; its paraphrase "
    "robustness (and the genre misses of X2) explains part of that contrast (lead decision D4).")],
  "Architecture: the R6-002 runner reads the frozen entry E42 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out (`studio song create --until plan`) on the frozen "
  "R6-141 paraphrase set; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e42/ and "
  "writes results to docs/lab/engineering/rounds/round6/results/E-42/ with manifest, attempts and deviations. Qt-free boundary: no "
  "product source, CMake or link change; the scripts insert scripts/experiments/ into sys.path explicitly and import the "
  "one stats package, and every product action goes through the shipped Release binaries named in the manifest. "
  "Tests: research.r6_e42 first runs the runner self-check and a dry run on a two-unit subset with the mock "
  "provider (manifest complete, outcome field present), then the full registered run.")

# ---------------------------------------------------------------- X metric construct validity
F(145, "Graded construct planting classes in the one planted-fixture generator (level set frozen by hash)", "X",
  [R + "001", R + "004", R + "018"], "T25", "build", "offline",
  ["C13-R1", "C15-R3", "C17-R2", "C15-R2"], [],
  ["src/analysis/transform_suite_constructs.cpp", "src/analysis/transform_suite.cpp", "tests/r6/metamorphic/levels/"],
  "Add construct planting classes to the single seeded planting library of R6-018 (src/analysis/transform_suite.cpp, "
  "one label schema; review lower-severity finding: one planted-fixture generator, reused rather than rebuilt) and "
  "generate labelled known groups and graded levels from the R6-004 songs, labels from construction: repetition level "
  "(0, 20, 40, 60, 80, 100% of bars replaced by repeats), loop vs form (one section looped vs the same material in an "
  "A-B-A' form), motif recurrence count (0..6 planted occurrences), and graded degradations (pitch-shuffle fraction, "
  "onset jitter in ticks, chord-mismatch fraction, register-collision count, velocity flattening, rhythmic density); "
  "the one-level `validity::degrade` of MG-287 becomes a preset of these classes rather than a second generator. The "
  "level set is generated once and its manifest sha256 is committed by this feature (review findings 8 and N15: the "
  "independence from metrics comes from the generator never reading or calling a metric implementation, labels being "
  "direct counts on the planted notes, and the hash freeze, not from batch order; other Round 6 features may change "
  "metric code before or after this one); the E43 entry freezes that hash for its main-set stratum and the runner "
  "refuses any other level set; levels of the sealed holdout songs are generated by the same library on the R6-230 "
  "evidence build after unsealing",
  ["core.r6_construct_levels", "core.r6_construct_levels_labels", "governance.r6_construct_levels_frozen"],
  "Each level is reproducible from (song, construct, level, seed); the planted quantity measured directly on the "
  "output equals its label (e.g. 40% planted gives 40% repeated bars); level 0 is byte-identical to the input; the "
  "committed manifest hash matches a regeneration; the generator source includes no metric header (checked)",
  ["tests/r6/metamorphic/levels/manifest.json"],
  "Behaviour: sensitivity tests run on known groups and graded levels whose truth comes from construction by a "
  "frozen generator, not from a metric (C13-R1, C15-R3). " + B_YL + "; " + B_MTMM + ".",
  "A level's directly counted quantity differs from its label, the level set changes after its hash was frozen "
  "without a deviation entry, or the generator reads a metric.",
  "R6-004 MGL songs; constructed variants only (no copied music).",
  [("Which constructs?", "Repetition, loop vs form, motif recurrence, pitch order, onset regularity, chord fit, "
    "register separation, dynamics, density; one planted quantity each."),
   ("Levels?", "6 graded levels per construct, 0 = untouched; 3 seeds per level."),
   ("Relation to R6-018 planted transforms?", "Same library and label schema; R6-018's classes label detector "
    "targets (motif variants), these classes label metric constructs; the seeded-edit and seeded-fault features add "
    "their classes to the same library where they plant faults."),
   ("Who may change the level set later?", "Nobody silently: a change needs a new manifest hash and a deviation "
    "entry in E43.")],
  "Architecture: construct planting classes in a new mg_core file (src/analysis/transform_suite_constructs.cpp) "
  "added to the one R6-018 planting library and its label schema; labels are direct counts on planted notes, and "
  "the generated level set's manifest hash is committed by this feature. Qt-free boundary: mg_core only, pure "
  "transforms over Composition, no metric header, no Qt or network; reachable through `studio validity levels`. "
  "Tests: core.r6_construct_levels and core.r6_construct_levels_labels (label equals counted quantity, level 0 "
  "byte-identical) in the core-only preset; governance.r6_construct_levels_frozen checks the hash and that no "
  "metric header is included.")

F(146, "Construct-validity statistics toolkit", "X", [R + "002", R + "121", R + "124"], "T25", "build", "offline",
  ["C13-R1", "C14-R1", "C13-R4"], [],
  ["scripts/experiments/validity.py", "scripts/experiments/validity.py", "tests/r6/metamorphic/stats/"],
  "Standard-library statistics for construct validity built on the one package scripts/experiments/stats.py (R6-002 resampling, "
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
  "independent metrics give about k; no statistics function is defined twice across scripts/experiments/ (checked)",
  ["tests/r6/metamorphic/stats/expected.json"],
  "Behaviour: construct validity and redundancy are computed by one tested, dependency-free toolkit on the shared "
  "statistics package (C13-R1, C14-R1). " + B_MTMM + ".",
  "Any statistic differs from its hand-computed value, or the toolkit re-implements a package function.",
  "Synthetic tables written for the tests.",
  [("Reuse R6-002 stats?", "Yes: resampling, Holm and Spearman come from the package scripts/experiments/stats.py (there is no "
    "scripts/experiments/stats.py module); this adds only AUC, Cliff's delta, Jacobi eigenvalues, clustering and the MTMM "
    "summaries."),
   ("Imports under `python -I`?", "The scripts insert scripts/experiments/ into sys.path explicitly before `from stats import "
    "...`, because `-I` leaves the script directory out."),
   ("Unknown metric values?", "Pairwise deletion with the count per pair reported; a metric unknown on more than "
    "20% of songs is excluded from the matrix and listed."),
   ("Correlation type?", "Spearman throughout (metrics have mixed scales); Pearson reported only as a secondary."),
   ("Effective-number definition?", "Primary: participation ratio (sum lambda)^2 / sum lambda^2; the other two "
    "reported beside it.")],
  "Architecture: `python -I` standard-library modules (scripts/experiments/validity.py, mtmm.py) built on "
  "the one package scripts/experiments/stats.py for resampling, Holm and Spearman, adding only AUC, Cliff's delta, Jacobi "
  "eigenvalues, clustering and MTMM summaries; they read the JSON tables of `studio validity levels|matrix`. "
  "Qt-free boundary: no numpy, no C++ or CMake. Tests: governance.r6_construct_stats and governance.r6_mtmm_stats "
  "compare every function with reference values on small tables and check no package function is redefined.")

F(147, "Metric documentation cards", "X", [R + "006", R + "138", R + "139", R + "061", R + "199"], "T25", "build",
  "offline", ["C13-R1", "C13-R2", "C14-R1"], [],
  ["include/midigenesis/analysis/metric_registry.h", "src/analysis/metric_registry.cpp",
   "src/cli/studio_metric_cards.cpp", "docs/lab/engineering/rounds/round6/metric-cards/"],
  "One card per registered metric, generated from the registry (definition/formula, unit, scope, direction, unknown "
  "conditions, source), the R6-006 validity record (construct, evidence status, failure modes, `diagnostic, not "
  "quality`), the R6-138 relation declarations and, once present, the E41/E43/E44 results: relation verdicts, "
  "sensitivity and monotonicity verdicts with intervals, redundancy cluster and closest partners; each field says "
  "`untested` until a result file supports it; the card renders fields of the one per-metric record R6-006 adds to "
  "the registry rather than a separate metadata layer (review finding N11: the result fields are added to the "
  "R6-006 MetricCard struct in metric_registry.h, no metric_cards.h); there is one card surface: this feature "
  "renders cards through R6-199's `midigenesis_ws studio metrics card <id>|--all` (adding the result fields to its "
  "JSON and a `--markdown <dir>` writer for docs/lab/engineering/rounds/round6/metric-cards/), and adds no separate validity-cards command",
  ["core.r6_metric_cards", "cli.r6_metric_cards_results"],
  "100% of registered metrics have a card; every non-`untested` verdict cites a result file and its entry hash; a "
  "card never states a quality reading; card JSON is byte-identical across two runs",
  ["docs/lab/engineering/rounds/round6/metric-cards/index.md", "docs/lab/engineering/rounds/round6/metric-cards/<metric-id>.md"],
  "Behaviour: each metric documents its definition, unit and validity status in one place, and the status changes "
  "only with a cited result (C13-R1). " + B_YL + ".",
  "A card claims a verdict without a cited result, or a registered metric has no card.",
  "Registry, R6-006 records, R6-138 table; E-41/43/44 results when present.",
  [("Duplicate of R6-006?", "No: R6-006 stores the record; cards render record plus relation and construct "
    "results and are the reader-facing view."),
   ("GUI?", "None in this feature; R6-199's tooltip shows the same card text, so the new fields reach it without a "
    "GUI change."),
   ("Second card command?", "No: R6-199 owns `studio metrics card`; this feature only extends its output, so there is "
    "one card surface across CLI, MCP catalog and tooltip."),
   ("Format?", "JSON (`midigenesis.metric-card.v1`) plus generated Markdown, one file per metric and an index.")],
  "Architecture: result fields (relation, sensitivity, monotonicity verdicts with intervals, redundancy cluster, "
  "citing result file and entry hash) on the R6-006 MetricCard struct in mg_core, filled from result files by a "
  "Qt-free loader; R6-199's handler src/cli/studio_metric_cards.cpp gains the fields and a Markdown writer, so no new "
  "command or file family appears. Qt-free boundary: mg_core and mg_studio_cli only. Tests: core.r6_metric_cards "
  "(every metric has a card, `untested` without a result) in the core-only preset; cli.r6_metric_cards_results checks "
  "byte-identical JSON across two runs and the citations on planted result files.")

F(148, "E43 known-groups and graded sensitivity of metrics to their constructs", "X",
  [R + "002", R + "145", R + "146", R + "139", R + "069", R + "235"], "T25", "experiment", "offline",
  ["C13-R1", "C15-R2", "C15-R3", "C17-R2"], ["E43"],
  ["tests/r6/e43/", "docs/lab/engineering/rounds/round6/results/E-43/"],
  "Run E43 on the R6-230 evidence build: the aggregate primary on the 12 sealed holdout songs (R6-004 holdout, "
  "unsealed by R6-235 only after R6-230 and verified against sealed.sha256; levels generated by the evidence build's planting "
  "library and their manifest hash recorded), and the per-metric known-groups and graded-level verdicts on the frozen "
  "R6-145 level set of the 24 main songs as secondaries, through `midigenesis_ws studio validity levels` and `studio "
  "analyze --all`; unit of analysis = song",
  ["research.r6_e43"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-43/result.md"],
  "See E43.", "See E43 null rule.", "R6-004 sealed holdout songs (primary, unsealed after R6-230) and the R6-145 "
  "levels built from the R6-004 main songs (secondary).",
  [("Construct-metric mapping?", "Frozen from R6-006 constructs before the run; a metric without a construct is "
    "`undetermined`, not failed."),
   ("Loop vs form?", "Reported as its own known-groups contrast for every repetition metric (C15-R3)."),
   ("Listening?", "None; verdicts are about constructed quantities, metrics stay diagnostics."),
   ("Why one aggregate primary?", "About 100 per-metric verdicts are not one confirmatory family (review 3 F4): "
    "the primary is one test on the holdout songs, and the per-metric verdicts are exploratory secondaries with "
    "Benjamini-Hochberg inside the entry."),
   ("Holdout not yet unsealed?", "Then the primary is `not_run: holdout_sealed`; the holdout files are added only "
    "after the R6-230 freeze and must match sealed.sha256, otherwise `not_run: holdout_hash_mismatch`."),
   ("Construct validity?", "No: E43 is a sensitivity check (a metric responds to its own construct as constructed); "
    "the result says so and names the limit that levels and labels are agent-written from definitions.")],
  "Architecture: the R6-002 runner reads the frozen entry E43 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out (`studio validity levels`, `studio analyze --all`) "
  "on the holdout songs (levels generated at run time, manifest hash recorded) and the hash-frozen R6-145 level "
  "set; the experiment adds only `python -I` scripts and frozen inputs under "
  "tests/r6/e43/ and writes results to docs/lab/engineering/rounds/round6/results/E-43/ with manifest, attempts and deviations. Qt-free "
  "boundary: no product source, CMake or link change; the scripts insert scripts/experiments/ into sys.path explicitly and "
  "import the one stats package, and every product action goes through the shipped Release binaries named in the "
  "manifest. Tests: research.r6_e43 first runs the runner self-check and a dry run on a two-unit subset with the "
  "mock provider (manifest complete, outcome field present), then the full registered run; the constant and random "
  "control metrics must fail.")

F(149, "E44 effective number of metrics on untouched realisations", "X",
  [R + "002", R + "146", R + "139", R + "069", R + "220"], "T25", "experiment", "offline",
  ["C13-R1", "C13-R4", "C14-R1", "C14-R2"], ["E44"],
  ["tests/r6/e44/", "docs/lab/engineering/rounds/round6/results/E-44/"],
  "Run E44 (reshaped by lead decision D4, no multitrait-multimethod framing): Spearman matrix over all registered "
  "metrics on 480 untouched realisations (24 R6-004 songs x 5 seeds x 4 engine families), the participation ratio and "
  "a PCA eigenvalue profile with a song-cluster bootstrap interval, redundancy clusters at |rho| >= 0.8; secondary "
  "stratum: the recorded LLM-written plans of the R6-220 corpus re-realised once each, reported separately, never "
  "pooled",
  ["research.r6_e44"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-44/result.md", "docs/lab/engineering/rounds/round6/results/E-44/matrix.json"],
  "See E44.", "See E44 null rule.", "R6-004 songs x 5 seeds x 4 engine families (untouched; primary); recorded "
  "plans from the R6-220 corpus (secondary stratum).",
  [("Why no MTMM?", "With self-declared construct labels and one author the convergent/discriminant contrast adds no "
    "independent evidence; the effective number is reported descriptively (D4)."),
   ("Why 480 realisations?", "A 110 x 110 matrix on 24 songs is rank-deficient; 480 realisations clustered in 24 "
    "songs give a stable eigenvalue profile, and the song-cluster bootstrap keeps the interval honest about the 24 "
    "independent sources."),
   ("Relation to E09?", "E09 gives seed variance per metric; E44 reports whether redundancy clusters are stable "
    "across seeds as a secondary."),
   ("Metrics unknown too often?", "Excluded above 20% unknown and listed by id; never imputed.")],
  "Architecture: the R6-002 runner reads the frozen entry E44 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out (`studio validity matrix`, `studio analyze --all`) "
  "on the untouched realisations, then the R6-146 toolkit; the recorded-plan stratum is read through the R6-220 "
  "corpus loader; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e44/ and writes "
  "results to docs/lab/engineering/rounds/round6/results/E-44/ with manifest, attempts and deviations. Qt-free boundary: no product "
  "source, CMake or link change; the scripts insert scripts/experiments/ into sys.path explicitly and import the one stats "
  "package, and every product action goes through the shipped Release binaries named in the manifest. Tests: "
  "research.r6_e44 first runs the runner self-check and a dry run on a two-unit subset (manifest complete, outcome "
  "field present), then the full registered run; the duplicated-metric control must cluster at |rho| = 1.")

F(150, "Validity results into metric cards and paper tables", "X",
  [R + "143", R + "148", R + "149", R + "147", R + "058"], "T25", "research-only", "offline",
  ["C13-R1", "C13-R2", "C14-R1"], [],
  ["scripts/experiments/validity.py", "docs/lab/engineering/rounds/round6/validity-summary.md"],
  "Fold E41, E43 and E44 results into the metric cards and the paper's metric tables through the R6-058 evidence "
  "bridge: per-metric relation, known-groups and monotonicity verdicts, redundancy clusters and the effective "
  "number; a summary page lists failing, redundant and undetermined metrics with their result files",
  ["governance.r6_validity_cards_cite_results", "docs.r6_validity_summary"],
  "Every card verdict cites a result file whose sha256 matches the R6-058 bridge; metrics without results stay "
  "`untested`; the summary's counts equal the cards' counts",
  ["docs/lab/engineering/rounds/round6/validity-summary.md", "regenerated docs/lab/engineering/rounds/round6/metric-cards/"],
  "Behaviour: validity results reach the cards and the paper automatically, including failures and nulls (C13-R1).",
  "A card or paper table shows a verdict not backed by a result file.",
  "E-41, E-43, E-44 result files.",
  [("Edit cards by hand?", "Never; regenerate from results."),
   ("Paper wording?", "The bridge supplies numbers; wording changes go through the research session."),
   ("Contrary results?", "Shown on the card and in the summary with the same prominence as passes.")],
  "Architecture: a `python -I` script (scripts/experiments/validity.py) reads the E41, E43 and E44 "
  "result files through the R6-058 evidence bridge, writes the verdict fields that R6-147 renders through `studio "
  "metrics card`, and regenerates docs/lab/engineering/rounds/round6/validity-summary.md. Qt-free boundary: governance-only Python, no "
  "C++ or CMake. Tests: governance.r6_validity_cards_cite_results fails on a card verdict without a matching "
  "result hash; docs.r6_validity_summary checks the summary counts equal the card counts.")

# ---------------------------------------------------------------- experiments
X(41, "Metamorphic census of metrics, engines and analyzers",
  "Do registered metrics, catalog engines and analyzers obey their declared metamorphic relations (" + RELS + ")?",
  ["C13-R1", "C20-R2", "C20-R3", "C03-R1", "C15-R4"], ["R6-143"],
  "Relations from R6-136 with expectations frozen in the R6-138 table (sha256 in this entry). Arms: identity "
  "transform (no-change baseline, must give 0 violations); each declared relation; a negative control relation "
  "(random pitch remap declared `invariant` for a pitch-order metric) that must be flagged. Components: every "
  "registered metric, every catalog engine and the analyzers listed in R6-140.",
  "24 R6-004 songs x 3 seeds x every applicable relation instance, plus 1,000 generated cases per relation and "
  "component class (R6-137). Unit = metric-relation pair (census of all declared pairs: counts, no interval). For "
  "the generated cases, which are a seeded sample, a pair with no violation bounds its violation rate below about "
  "0.003 (rule of three), stated as the detectable rate.",
  "Count and share of metric-relation pairs with declared `invariant` or `equivariant` expectation that hold on all "
  "cases.",
  "Per relation and per family violation counts; engine and analyzer verdicts; shrunk counterexample size; "
  "inapplicable-case counts; negative-control detection.",
  "Weight check: pass/fail of the declared relations against the frozen expectation table (zero violations required), "
  "counts and proportions, no interval, no p-value and no claim family. Every violation is shrunk (R6-137) and listed "
  "with seed and counterexample.",
  "Fixed case counts; no early stop; `--max-seconds` exhaustion is reported as incomplete, never as a pass.",
  "offline",
  "Any declared-invariant or declared-equivariant pair with a reproducible counterexample, or the negative control "
  "not flagged (the harness then cannot detect violations and the run is void).",
  "C13/C20 may say every metric and engine was checked against the named relations, with counts and the detectable "
  "rate; a check moves no claim reason.",
  "No violations at this n: reported with the rule-of-three bound; the claim states what was and was not covered.",
  "Violating metrics and engines are named in the paper and marked `relation failed` on their cards; C13-R1 and "
  "C20-R2 are narrowed to the components that hold.",
  weight="check", methods=["rule_of_three"], fallback="descriptive", moves=[],
  support_rule="check passes when violations == 0 on every declared invariant or equivariant pair and the negative control is flagged")

X(42, "Brief-paraphrase robustness of the offline parser",
  "Does the offline plan path (the no-LLM parser baseline) extract the same explicit targets from strictly "
  "meaning-preserving paraphrases of a brief?",
  ["C01-R1", "C01-R3", "C03-R3"], ["R6-144"],
  "Measured path: offline prose parser (`compilePrompt`/`planFromConstraints`) through `studio song create --until "
  "plan`. Pipeline check only: mock provider with authored replies, labelled `mock`, never analysed. No replay arm "
  "(lead decision D4). Paraphrases: the R6-141 set, narrowed to strictly meaning-preserving quasi-paraphrase classes "
  "of Bhagat and Hovy 2013 (doi:10.1162/coli_a_00166): synonym substitution, function-word variation, change of "
  "voice, verb/noun conversion, reorder and numeral spelling; classes that can drop a target or need inference "
  "(repetition/ellipsis, unit conversion) are excluded; manifest hash committed before any feature that runs the "
  "parser (hash in this entry). Baseline: original brief vs itself (identity, must agree 100%). Ablation: paraphrases "
  "using one class at a time to locate sensitivity.",
  "24 briefs x 10 paraphrases = 240 pairs; unit = brief (mean agreement over its paraphrases; briefs are sampled from "
  "the declared 8 genres x 3 constraint levels). Brief-cluster bootstrap for the primary; precision-only (half-width "
  "about 0.03 at agreement 0.95).",
  "Offline-parser explicit-field agreement rate (tempo, metre, key, length, section count all equal to the "
  "original's), brief-cluster bootstrap 95% CI.",
  "Per-field agreement including genre (which explains part of the X2 genre misses); silent-default rate (field "
  "filled by fallback rather than the brief); per-class agreement; parse-failure rate.",
  "Weight check (pass/fail against the threshold 0.90 frozen before the run; no p-value, no claim family): percentile "
  "brief-cluster bootstrap 95% CI (10,000 resamples, seed 20261203) for the primary, passed when the lower bound is at "
  "least 0.90; pre-named fallback if the runner refuses the cluster bootstrap at 24 clusters: t interval on the 24 "
  "brief means; per-field and per-class agreement reported with brief-cluster bootstrap intervals, descriptively.",
  "Fixed n; no interim looks.", "offline",
  "Offline-parser agreement below 0.90 (upper CI bound below 0.90) or any field with agreement below 0.90.",
  "C01-R3 may say the offline parser baseline extracts explicit targets robustly under the tested meaning-preserving "
  "paraphrase classes; this describes the baseline the LLM arms are compared with, not the LLM path; a check moves no "
  "claim reason.",
  "Agreement not distinguishable from 0.90: reported with the interval; claim limited to the classes that held.",
  "The parser drops or alters targets under paraphrase: the failing classes and silent defaults are named, "
  "C01-R1/C01-R3 narrowed and a parser bug filed.",
  seeds="Seeds from the 20261203 family listed in the R6-141 manifest; build recorded with compiler full "
        "version and flags (R6-003): the R6-230 evidence build (source commit, preset and compiler version decide "
        "the build; the binary sha256 is informational); paraphrase set pinned by manifest hash; entry hash checked by the R6-002 runner. "
        "Offline parser plus the mock pipeline check only (0 USD); no provider call, no silent provider fallback or "
        "switch. Optional extension (not part of pass; needs a new owner cap): a pinned paid or local model arm.",
  weight="check", methods=["cluster_bootstrap_ci"], fallback="cluster_mean_t", moves=[],
  support_rule="check passes when the brief-cluster 95% CI lower bound of explicit-field agreement >= 0.90 and every field agreement >= 0.90")

X(43, "Known-groups and graded sensitivity of metrics to their constructs",
  "Do the metrics with a declared construct, taken together, respond to their own constructs as constructed on songs "
  "that no Round 6 instrument author has seen (the sealed holdout set), and which single metrics separate constructed "
  "known groups and respond monotonically to graded planted levels? (A sensitivity check, not a construct-validity "
  "claim.)",
  ["C13-R1", "C15-R2", "C15-R3", "C17-R2"], ["R6-148"],
  "Known groups and 6 graded levels per construct from R6-145 (repetition, loop vs form, motif recurrence, pitch "
  "order, onset regularity, chord fit, register separation, dynamics, density), generated by the one planting "
  "library, which includes no metric header and calls no metric (checked by R6-145). Two strata, never pooled: (H, "
  "primary) the 12 songs of the R6-004 sealed holdout set (tests/fixtures/r6/holdout/, written by a separate agent "
  "session that never saw the Round 6 instruments; hashes committed in sealed.sha256 before any registered run), "
  "unsealed by R6-235 only after the R6-230 evidence build freeze and verified against those hashes; their levels are generated "
  "at run time by the planting library of the evidence build from (song, construct, level, seed), and the generated "
  "set's manifest hash is recorded; (M, secondary) the 24 R6-004 main-set songs with the level set frozen by its "
  "manifest hash when R6-145 merged (hash in this entry; the runner refuses another set). The freeze makes the levels "
  "independent of metric values; it does not claim they predate every Round 6 metric change. Construct-to-metric map "
  "and expected direction frozen from R6-006 before the run. Baselines: level 0 (untouched); shuffled level labels "
  "(permutation null, secondary). Controls: a constant metric and a seeded random metric that must fail. Run on the "
  "R6-230 evidence build only.",
  "H: 12 holdout songs x 6 levels x 3 seeds per construct; unit of analysis = song (n = 12; seed mean per song and "
  "level). With 12 paired songs the smallest exact one-sided Wilcoxon signed-rank p is 1/4096. Power (RP-175, "
  "power_recheck.py): exact one-sided Wilcoxon signed-rank test, n = 12, one-sided alpha 0.05; at d 0.8 power 0.67 at "
  "the family level (C13-R1 has two members, Holm first step 0.025) and 0.28 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); the MDE is stated before "
  "the run. M: 24 songs, same "
  "design, for the per-metric verdicts (descriptive precision: song-bootstrap CI half-width about 0.1 for a median "
  "rho near 0.8). Limits: levels, labels and the construct map are agent-written from metric definitions, so a pass "
  "shows sensitivity to the constructed quantity only.",
  "One aggregate primary on stratum H: per holdout song, the mean over all construct-declared metrics of the "
  "direction-signed Spearman rho between planted level and metric value, minus the frozen threshold 0.8; one one-sided "
  "exact Wilcoxon signed-rank test over the 12 song values (one p-value), with the Hodges-Lehmann shift.",
  "Per-metric verdicts on stratum M (about 100 metrics): monotonicity = median per-song Spearman rho >= 0.8 with "
  "song-bootstrap CI lower bound > 0 in the declared direction; verdicts `holds`, `fails`, `undetermined` (CI spans "
  "the threshold); per-metric permutation p against shuffled levels, Benjamini-Hochberg within the entry's "
  "exploratory family (never a claim family); the same per-metric verdicts on stratum H and their agreement with M. "
  "Known-groups AUC and Cliff's delta derived from it (2 AUC - 1; level 0 vs level 5; loop vs form); dead zones; isotonic violations; leakage "
  "onto non-target constructs (rho of the metric with other constructs' levels); control metrics' verdicts. Two "
  "registered secondaries moved here from the cut red-team battery (one analysis each, no second verdict ledger): "
  "RT-C15-2, acceptance rate of the shipped self-calibrated recurrence bands on the graded planted degradations "
  "(counterargument upheld if acceptance > 0.5 at the middle strength); RT-C16-1, cross-part metrics on true vs "
  "shuffled part pairings within each song (counterargument upheld if the standardised difference is within 0.2).",
  "Primary: one-sided exact Wilcoxon signed-rank test of the 12 holdout song values (mean signed rho minus 0.8) "
  "against 0, Hodges-Lehmann shift with song-resampling percentile bootstrap 95% CI (10,000, seed 20261203); the entry "
  "records its raw p only and joins family C13-R1, whose Holm adjustment is computed once in R6-090 over the family's "
  "final primaries. Pre-named fallback if the runner refuses the Wilcoxon test: exact sign test on the same 12 "
  "values. Secondaries: song-cluster percentile bootstrap intervals and permutation p per metric, Benjamini-Hochberg "
  "at q 0.05 within the entry (exploratory; per-metric verdicts never enter a claim family and never move a claim).",
  "Fixed n; no interim looks.", "offline",
  "The primary does not support (Holm-adjusted p >= 0.05 in family C13-R1, or Hodges-Lehmann shift <= 0: on holdout "
  "songs the metrics do not reach mean signed rho 0.8 for their constructs), or a control metric passes (the test is "
  "void).",
  "C13-R1 may report that the construct-declared metrics, taken together, respond to their constructs as constructed "
  "on independently written holdout songs (a sensitivity check with an interval over 12 songs), not that any metric is "
  "construct-valid; the per-metric verdicts and C15-R3's loop-vs-form separation are described as secondaries.",
  "No aggregate sensitivity distinguished at the stated MDE: the paper says construct capture on holdout songs is "
  "unshown; per-metric verdicts stay descriptive on the cards.",
  "The aggregate falls below the threshold (shift below 0 with the CI below 0): C13-R1 is narrowed; failing metrics "
  "are named, their cards say `construct failed`, and the paper stops using them as evidence for that construct.",
  weight="contrast", family="C13-R1",
  methods=["wilcoxon_signed_rank_exact", "hodges_lehmann", "percentile_bootstrap_ci", "spearman", "mann_whitney_auc",
           "permutation_test", "cluster_bootstrap_ci", "bh_fdr"],
  fallback="sign_test", moves=["C13-R1"],
  support_rule="holm_p < 0.05 (family C13-R1, computed in R6-090) and hodges_lehmann_shift > 0 on the 12 holdout songs")

X(44, "Effective number of metrics on untouched realisations",
  "How many distinct dimensions do the >=100 registered metrics measure on untouched realisations?",
  ["C13-R1", "C13-R4", "C14-R1", "C14-R2"], ["R6-149"],
  "Spearman correlation matrix over all registered metrics on untouched realisations only (no planted levels, which "
  "would build structure in by construction): 24 R6-004 songs x 5 seeds x 4 engine families = 480 realisations. No "
  "multitrait-multimethod framing (lead decision D4: construct labels are self-declared). Baselines: the same metrics "
  "on column-shuffled data (null for the effective number); a duplicated-metric control (one metric entered twice must "
  "cluster at |rho| = 1). Secondary stratum: recorded LLM-written plans from the R6-220 corpus, each re-realised once, "
  "analysed separately and never pooled.",
  "Unit = realisation, clustered by source song (24 clusters); every interval resamples songs, then realisations "
  "within songs, so the 24 independent sources bound the precision (stated). Precision-only, descriptive.",
  "Effective number of metrics (participation ratio of the Spearman matrix eigenvalues) with song-cluster bootstrap "
  "95% interval.",
  "PCA eigenvalue profile and the number of components reaching 80% and 90% of variance; cluster count at |rho| >= "
  "0.8 with membership; redundancy partners per metric; cluster stability across seeds (cross-reference E09); the "
  "recorded-plan stratum's effective number beside the primary.",
  "Song-cluster percentile bootstrap (10,000, seed 20261203, R6-124 routine) for the effective number; column-shuffle "
  "null distribution reported beside it; descriptive cluster report; no hypothesis test.",
  "Fixed corpus; no interim looks.", "offline",
  "The duplicated-metric control does not cluster (the analysis is void); otherwise descriptive (no falsifier).",
  "C13 may state the effective number with its interval beside the metric count; C14 may use the redundancy clusters "
  "as the per-pair conflict reference; descriptive (weight census, no family), it moves no claim reason. The "
  "recorded-plan stratum re-analyses plans X8 already analysed and is labelled as such.",
  "Not applicable for a descriptive estimate; an interval wider than the metric count's meaning is reported as "
  "achieved.",
  "A small effective number: the paper's metric count is replaced by the effective number and redundant metrics are "
  "named.",
  weight="census", methods=["spearman", "cluster_bootstrap_ci"], fallback="descriptive", moves=[],
  support_rule="descriptive: effective number with its song-cluster interval; void if the duplicated-metric control does not cluster; never moves a claim")
