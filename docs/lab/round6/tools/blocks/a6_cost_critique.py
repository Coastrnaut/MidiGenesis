"""Round 6 design block A6: performance census (phase Y, theme T26) and critique faithfulness (phase Z, T27).

Feature ids R6-151, R6-157..R6-164, R6-210, R6-211; experiments E46..E48.
Rework 2026-12-03 (lead decision D4): the cost and token model, run forecast, latency model and the E45 calibration
(former R6-153..R6-156) are cut: per-call cost is tokens times published price and forecasting about 300 recorded calls
answers no paper question; a descriptive table of recorded tokens, USD and wall_ms per arm belongs to E13 (owned
elsewhere). The CI performance budgets (former R6-152) are cut because shared runners make them flaky. E46 is a
descriptive census (weight census); E47 is a confirmatory contrast in family C06 and carries the former red-team case
RT-C05-1; E48 is descriptive (weight census). Stored critiques are read through the recorded-plan corpus loader R6-220
(block A10), which replaces the cut cassette corpus. The counterfactual fault classes are defined here and planted
through the one R6-018 library. Research basis verified on 2026-12-03 (Crossref API for DOIs,
arXiv API for preprints; OpenAlex not used):
Jacovi, Goldberg 2020 "Towards Faithfully Interpretable NLP Systems: How Should We Define and Evaluate Faithfulness?",
  ACL 2020, doi:10.18653/v1/2020.acl-main.386 (arXiv:2004.03685)
Lanham et al. 2023 "Measuring Faithfulness in Chain-of-Thought Reasoning", arXiv:2307.13702
Turpin, Michael et al. 2023 "Language Models Don't Always Say What They Think", arXiv:2305.04388
Atanasova, Camburu, Lioma, Lukasiewicz 2023 "Faithfulness Tests for Natural Language Explanations", ACL 2023 (short),
  doi:10.18653/v1/2023.acl-short.25 (arXiv:2305.18029)
Min, Krishna, Lyu, Lewis et al. 2023 "FActScore", EMNLP 2023, doi:10.18653/v1/2023.emnlp-main.741 (arXiv:2305.14251)
Georges, Buytaert, Eeckhout 2007 "Statistically rigorous Java performance evaluation", OOPSLA 2007,
  doi:10.1145/1297027.1297033
Kalibera, Jones 2013 "Rigorous benchmarking in reasonable time", ISMM 2013, doi:10.1145/2464157.2464160
Laaber, Leitner 2018 "An evaluation of open-source software microbenchmark suites for continuous performance
  assessment", MSR 2018, doi:10.1145/3196398.3196407
Daly, Brown, Ingo, O'Leary et al. 2020 "The Use of Change Point Detection to Identify Software Performance Regressions
  in a Continuous Integration System", ICPE 2020, doi:10.1145/3358960.3375791
Hyndman, Koehler 2006 "Another look at measures of forecast accuracy", Int. J. Forecasting,
  doi:10.1016/j.ijforecast.2006.03.001
Chen, Zaharia, Zou "FrugalGPT", arXiv:2305.05176 (already in docs/lab/paper/bibliography.bib)

Existing code this block extends (all verified in C:/GIT/MidiGenesis on 2026-12-03): src/ai/budget.cpp and
include/midigenesis/ai/budget.h (user prices, pessimistic input bound ceil(chars/2)+16 per turn, attempt records, no
shipped prices), include/midigenesis/ai/audit.h (AuditRecord has no latency field; manuscript Section 3.4 and
paper-code-mismatches item 18 say latency is not recorded), src/workspace/cost_token_view.cpp (GUI-only cost view),
scripts/performance_gate.py with docs/lab/engineering/rounds/round3/performance/gate-manifest.json and tests/perf/ (MG-551 studio GUI gate:
paint/edit/save/open journeys, not engines or the song pipeline), .autonomy/evidence/real-runs-20261201/spend.jsonl
(1,471 dispatch and 1,470 result lines, with input_upper_estimate, max_tokens, worst_usd, reported tokens, wall_ms and
charged_usd), .autonomy/evidence/MG-642/real-song/ (wire-claude.jsonl, stages S4 guard facts, S5a critique and S5b
critic diff citing facts F1..Fn), .autonomy/evidence/MG-375/*/result.json, src/orchestration/independent_critic.cpp
(deterministic localized findings, provider commentary rejected only when it claims listening),
src/analysis/localization.cpp (deviation from the song's own median), src/orchestration/critique_iteration.cpp,
src/orchestration/prompt_kit.cpp, tests/tools/real_validation.cpp.
Does not duplicate: R6-046/E13 (cap-hit and refusal census), R6-032 (mock provider), R6-220 (the recorded-plan corpus
loader, which R6-158 and R6-160 read instead of re-mining).
New files: src/orchestration/critique_check*.cpp,
include/midigenesis/orchestration/critique_check*.h, src/cli/studio_bench.cpp,
src/cli/studio_critique_*.cpp, src/mcp/critique_check_tools.cpp (a read-only product MCP tool over mg_core, not a
probe), scripts/experiments/evidence.py, tests/r6/bench/, tests/r6/critique/. Review fixes: every CLI front end is a
`midigenesis_ws studio <group> <verb>` command registered in the R6-061 table (finding 2), in a file named
src/cli/studio_*.cpp that src/cli/studio_sources.cmake collects with no CMake edit (finding 3); verdicts travel in
`result.outcome` under the one R6-061 exit-code table (finding 13); R6-158 is split into the statement splitter
(R6-158) and the fact matcher (R6-210), and the E48 checker is validated on statements from a separate frozen template
generator (R6-211), not on statements written by the checker author (findings 8 and 14).
"""
from r6_features import F, PH, THEMES, R, FIX
from r6_themes import th, OFF
from r6_experiments import X

PH.update({
    "Y": "Round 6 performance census",
    "Z": "Round 6 critique faithfulness",
})
THEMES.update({
    "T26": "Performance scaling census",
    "T27": "Critique and explanation faithfulness",
})

B_BENCH = ("Basis: Georges et al. 2007, doi:10.1145/1297027.1297033; Kalibera & Jones 2013, "
           "doi:10.1145/2464157.2464160")
B_FAITH = ("Basis: Jacovi & Goldberg 2020, doi:10.18653/v1/2020.acl-main.386; Min et al. 2023 (FActScore), "
           "doi:10.18653/v1/2023.emnlp-main.741")
B_CF = ("Basis: Atanasova et al. 2023, doi:10.18653/v1/2023.acl-short.25; Lanham et al. 2023, arXiv:2307.13702; "
        "Turpin et al. 2023, arXiv:2305.04388")
NOCLAIM = ("Construct stated narrowly: support of critique statements by measured facts and sensitivity to planted "
           "counterfactuals, not faithfulness to model internals (Jacovi & Goldberg) and not musical judgement.")
BENCH_GRID = "bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16}"

th("T26", "C20-R4 (and manuscript limitation 13: no systems measurements)",
   "The offline pipeline's wall time and memory can be described against note count on the R6-230 evidence build and "
   "one stated host, from single-process timings taken through the shipped CLI (E46, descriptive).",
   "None as a claim test: E46 is descriptive (weight census, no family, moves no reason); a stage that is missing "
   "from the timing report voids the run.",
   "Per-stage scaling sweeps; same-host repeat of the whole census as a noise description; 39 default metrics vs "
   "`--all` as ablation.",
   OFF, "The paper reports no systems measurements beyond command wall time.",
   "E46 carries weight census (descriptive): the paper may replace 'no systems measurements' with the described "
   "timings for the stated host and build, labelled as single-process timings taken without load control (parallel "
   "agents may share the machine); it never moves a claim reason. A stage that looks superlinear is named with its "
   "range.")
th("T27", "C04-R3, C05-R1, C06-R1, C06-R4",
   "Critique statements can be mapped to measured metric facts and locators; the independent critic mentions planted "
   "faults and stops after the fix (E47); the checker recovers the labels of statements from a separate frozen "
   "generator, stored and mock LLM critiques carry a described unsupported-statement rate with its n, and findings are "
   "stable when local facts are unchanged (E48).",
   "E47: the song-level localisation advantage over the random-locator baseline does not support (Holm-adjusted p >= "
   "0.05 in family C04-R3, or shift <= 0); E48: checker "
   "validation fails on the independently generated R6-211 set (recall of unsupported or contradicted statements below "
   "0.9 or false-flag rate above 0.02).",
   "Random-locator baseline; flag-threshold ablation (0.10/0.15/0.25); guard-fact detector arm; faithful vs planted-"
   "unsupported mock scripts; a separate frozen statement generator (R6-211) for checker validation; stored Round 5 "
   "critiques read through the R6-220 corpus loader, described with their n.",
   OFF, "The paper says LLM critic roles add nothing claimed beyond deterministic analyzers, yet no check verifies that "
   "critique text matches measurements, and the deterministic critic misled on 2 of 4 songs in the MCP trial.",
   "Support (E47, weight contrast, family C04-R3, one song-level primary): C04-R3 cites the critic's localisation "
   "advantage over a random locator with its interval; E48 (weight check) validates the checker against a frozen "
   "threshold and describes the unsupported-statement rate with its n; it moves no claim reason. Null: rates reported "
   "with wide intervals and the claim says support is unmeasured beyond literal facts. Contrary: the critic misses "
   "planted faults or LLM critiques are mostly unsupported; C04-R3/C06-R4 are narrowed and the guard is made default.")

# ---------------------------------------------------------------- Y performance and cost model
F(151, "Headless performance benchmark suite for engines, analysis and the song pipeline", "Y",
  [R + "001", R + "004", R + "005", R + "061"], "T26", "build", "offline", [], [],
  ["src/cli/studio_bench.cpp", "scripts/experiments/evidence.py", "tests/r6/bench/"],
  "Ship `midigenesis_ws studio bench run` (studio envelope, JSON out, R6-061 exit-code table: a completed benchmark "
  "exits 0 with `result.outcome` ok|stage_failed and the failed stage named, bad input exits 2 or 5; batch through "
  "`studio run --script`): "
  "times each registered engine, `mgl compile`, `analyze --all`, the independent critic, SMF and MusicXML export and "
  "the offline full-song pipeline (brief, offline parser plan, compile, analyze, export) on deterministic synthetic "
  "songs over " + BENCH_GRID + "; per cell 2 warm-up and 10 measured iterations in each of 3 process invocations; "
  "reports median, p95, bootstrap CI of the median, note count, peak working set and host metadata (CPU, logical "
  "processor count, RAM, OS, compiler full version, build type, source commit and preset of the build) without "
  "personal paths; Windows has no load average, and the tool records no load figure and never refuses to run on load",
  ["cli.r6_bench_smoke", "governance.r6_bench_report_schema"],
  "Smoke run on the small grid corner produces a schema-valid report with every stage, host metadata and "
  "invocation-level medians; a Debug build is labelled, never compared silently; no personal path in "
  "the report",
  ["tests/r6/bench/smoke-report.json", "docs/lab/engineering/rounds/round6/bench/schema.md"],
  "Behaviour: engine, analysis and pipeline cost is measurable from the shipped CLI with repeated, invocation-aware "
  "timings (answers manuscript limitation 13, no systems measurements). " + B_BENCH,
  "A stage is missing from the report, a single-iteration timing is reported as a result, or host metadata is absent.",
  "Synthetic songs generated by seed (20261203 family) at each grid cell, plus the 24 " + FIX + " for realism checks.",
  [("Why invocation-level repeats?", "Kalibera & Jones: variance arises between process runs, so the tool supports 3 "
    "invocations x 10 iterations with 2 warm-ups as its default; counts are configurable and recorded (E46 uses one "
    "process invocation per cell and says so)."),
   ("Memory measurement?", "Peak working set via the Windows process API in the studio handler only; mg_core stays "
    "free of OS and Qt calls."),
   ("GUI timings?", "Out of scope; the MG-551 studio gate (scripts/performance_gate.py) keeps GUI journeys."),
   ("Clock?", "std::chrono::steady_clock in the CLI; core functions are timed from outside, never instrumented with "
    "global state.")],
  "Architecture: studio handler (src/cli/studio_bench.cpp in mg_studio_cli, Qt-free) calls mg_core entry points "
  "directly and serialises JSON; peak working set read through the Windows process API in that handler only; Python "
  "under scripts/experiments/evidence.py (`python -I`) validates reports and aggregates; mg_core (Qt-free) is unchanged.")

F(157, "E46 performance scaling census", "Y", [R + "002", R + "003", R + "151", R + "061"], "T26",
  "experiment", "offline",
  ["C20-R4"], ["E46"], ["tests/r6/e46/", "docs/lab/engineering/rounds/round6/results/E-46/"],
  "Run E46: descriptive single-process timings of the full pipeline and each stage over " + BENCH_GRID + " on the "
  "R6-230 evidence build and one stated host, with no load check (parallel agents may share the machine; the result "
  "says so); weight census, no family, moves no claim reason; optional second-host arm (not part of pass; needs owner "
  "hardware)",
  ["research.r6_e46"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-46/result.md"], "See E46. " + B_BENCH, "See E46 null rule.",
  "Synthetic seeded songs per grid cell; the 24 R6-004 songs as realism points.",
  [("Host?", "The engineering machine, metadata recorded; results are per host."),
   ("Load control?", "None (lead decision F3): Windows has no load average and the parallel-slot regime never gives "
    "an idle machine, so E46 is descriptive single-process timing; the logical processor count is recorded, no run "
    "is refused or repeated because of load, and the result labels every timing as taken without load control."),
   ("Build?", "The R6-230 evidence build (source commit, preset, compiler full version and flags; the runner refuses "
    "another source commit as `not_run: wrong_build`); the binary sha256 is recorded as information only; Debug is "
    "never timed."),
   ("Registered run inside ctest?", "No: research.r6_e46 runs only the runner self-check and the dry run; the "
    "registered run is started with `python -I scripts/experiments/run_experiment.py E46` outside ctest, so the parallel test "
    "jobs never share the timed process window.")],
  "Architecture: the R6-002 runner reads the frozen entry E46 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out (`studio bench run`, one process invocation per "
  "cell) over the frozen grid, without any load check; the experiment adds only `python -I` scripts and frozen inputs under "
  "tests/r6/e46/ and writes results to docs/lab/engineering/rounds/round6/results/E-46/ with manifest, attempts and deviations. Qt-free "
  "boundary: no product source, CMake or link change; the scripts insert scripts/experiments/ into sys.path explicitly and "
  "import the one stats package, and every product action goes through the shipped Release binaries named in the "
  "manifest. Tests: research.r6_e46 runs the runner self-check and a dry run on a two-unit subset with the "
  "mock provider (manifest complete, outcome field present); the full registered run is started by the runner "
  "outside ctest (timings taken inside a parallel ctest run would mix with other test processes).")

# ---------------------------------------------------------------- Z critique faithfulness
F(211, "Frozen critique statement generator for checker validation", "Z", [R + "004", R + "069"], "T27",
  "research-only", "offline", ["C04-R3", "C06-R4"], [],
  ["scripts/experiments/validity.py", "scripts/experiments/critique_templates.json",
   "tests/r6/critique/validation_set/"],
  "Added for review findings 8 and 14: a deterministic template generator, written and frozen before any checker "
  "code exists (R6-158 and R6-210 depend on it) and by a different feature agent than the checker, writes the E48 "
  "validation set from measured facts of the R6-004 songs (`midigenesis_ws studio analyze --all`): statements of six "
  "construction classes (true with the stated precision, altered number, wrong bar, wrong direction, invented metric, "
  "taste or advice) in several surface forms per class (sentence order, number format, metric alias, locator "
  "phrasing, hedges), 600 statements (200 supported, 200 contradicted or unsupported, 200 not checkable), each with "
  "its construction label; the template list is frozen with a sha256 manifest and the checker features may read the "
  "output only through that manifest",
  ["governance.r6_critique_validation_set"],
  "Regeneration is byte-identical; every statement carries a construction label and its source fact; the manifest "
  "hash is recorded before R6-158 starts; the generator imports nothing from the checker paths (checked)",
  ["tests/r6/critique/validation_set/manifest.json", "tests/r6/critique/validation_set/README.md"],
  "Behaviour: the critique checker is validated on statements whose labels come from a separate frozen generator, "
  "not from the checker's author, so validation does not measure one author's agreement with itself (C04-R3, C06-R4). "
  + B_FAITH,
  "A label disagrees with the construction, regeneration differs, or the set changes after checker code exists.",
  "Measured facts of the R6-004 songs; templates written for the project.",
  [("Why a separate feature?", "So the agent that writes the checker never writes the statements it is scored on."),
   ("Limits?", "Template statements are cleaner than free model prose; E48 therefore also reports the splitter's "
    "recall on real stored text (R6-158) and treats stored critiques descriptively."),
   ("Language?", "English; `python -I`, standard library only, explicit sys.path insert for scripts/experiments/.")],
  "Architecture: a `python -I` standard-library generator (scripts/experiments/validity.py with "
  "templates.json) writes the 600-statement E48 validation set from measured facts of the R6-004 songs and a "
  "sha256 manifest, frozen before any checker code exists. Qt-free boundary: no C++ or CMake; facts come from "
  "`studio analyze --all` output files. Tests: governance.r6_critique_validation_set checks byte-identical "
  "regeneration, class counts and that every statement carries its construction label.")

F(158, "Critique statement splitter with a recall test on real stored text", "Z", [R + "001", R + "220", R + "211"], "T27",
  "build", "offline", ["C04-R3", "C06-R4", "C05-R1"], [],
  ["src/orchestration/critique_check.cpp", "include/midigenesis/orchestration/critique_check.h",
   "tests/r6/critique/splitter/"],
  "Split from the former single checker (review finding 14): a deterministic rule-based splitter that turns critique "
  "text (independent-critic findings, provider commentary, S5a-style findings with facts F1..Fn, MGL critic-diff "
  "`expected` claims, specialist critique turns) into atomic statements with their parts (numeric claim, metric or "
  "alias, locator: bar, section, track, note id; direction: too high/low, rises/falls) and marks taste, advice and "
  "listening claims as not checkable; it does not decide support (the fact matcher is R6-210). Its own recall test "
  "runs on real stored text: the MG-642 S5a/S5b critiques and any MG-286/MG-375 commentary in the R6-220 corpus, "
  "with reference statement boundaries and parts derived mechanically from the deterministic critic facts those "
  "texts cite (fact ids F1..Fn and their metric, bar and value), not hand-labelled by the splitter's author",
  ["core.r6_critique_splitter", "core.r6_critique_splitter_real_recall"],
  "On the frozen R6-211 set the splitter recovers every statement with its parts; on the real stored text its "
  "statement recall against the fact-derived references is reported with its n (small n stated, not padded); output "
  "is byte-identical across runs",
  ["tests/r6/critique/splitter/real-text-recall.json", "core test logs"],
  "Behaviour: critique text is cut into checkable statements by fixed rules, and the cut is measured on real stored "
  "prose as well as on templates (C04-R3, C06-R4). " + NOCLAIM + " " + B_FAITH,
  "A statement of the frozen set is lost or merged, or the real-text recall is not reported.",
  "R6-211 validation set (read through its manifest only); stored Round 5 critiques from the R6-220 corpus.",
  [("LLM-based statement splitting?", "No; deterministic rules only, so the splitter is not itself an unsound judge."),
   ("Language?", "English critique text; other languages are reported as not checkable."),
   ("Real-text references?", "Derived by a script from the fact ids each stored critique cites; statements without a "
    "fact id are counted as `no reference` and reported, never labelled by hand.")],
  "Architecture: a deterministic rule-based splitter in mg_core src/orchestration (critique_check.h/.cpp) that "
  "turns critique text into atomic statements with numeric claim, metric alias, locator and direction, reusing the "
  "analysis registry ids and the independent-critic finding schema. Qt-free boundary: mg_core only, no Qt or "
  "network. Tests: core.r6_critique_splitter on the R6-211 set and core.r6_critique_splitter_real_recall on the "
  "stored MG-642 critiques read through the R6-220 corpus.")

F(210, "Critique fact matcher and support labeller", "Z", [R + "158", R + "211"], "T27", "build", "offline",
  ["C04-R3", "C06-R4", "C05-R1"], [],
  ["src/orchestration/critique_check_match.cpp", "include/midigenesis/orchestration/critique_check_match.h",
   "tests/r6/critique/matcher/"],
  "Split from R6-158 (review finding 14): maps each statement from the splitter to a measured fact (CriticReport "
  "findings, guard facts, `studio analyze --all` values) and labels it supported, contradicted (number outside its "
  "stated precision, wrong direction, wrong locator), unsupported (no matching fact) or not checkable; outputs a "
  "statement map with locators and the fact each statement used",
  ["core.r6_critique_match"],
  "On the frozen R6-211 set (labels from the separate generator) the matcher's label equals the construction label for "
  "every item, or each disagreement is listed (no tuning against the set after its first scored run); numbers are "
  "compared at the stated precision; output is byte-identical across runs",
  ["tests/r6/critique/matcher/validation-report.json", "core test logs"],
  "Behaviour: every critique statement is tied to a measured fact and locator or flagged as unsupported or "
  "contradicted (C04-R3, C06-R4). " + NOCLAIM + " " + B_FAITH,
  "A constructed contradicted or unsupported statement is labelled supported.",
  "R6-211 validation set; measured facts of R6-004 songs.",
  [("Metric aliases?", "From the registry display names and the prompt-kit fact labels; unknown aliases mean "
    "unsupported, never guessed."),
   ("Advice statements?", "Not checkable unless they state an expected measured value, which is then checked as a "
    "prediction against the post-change facts when available."),
   ("Tuning on the validation set?", "Forbidden after the first scored run; the first run's report is kept.")],
  "Architecture: a fact matcher in mg_core src/orchestration (critique_check_match.h/.cpp) beside the splitter "
  "maps each statement to a measured fact and labels it supported, contradicted, unsupported or not checkable. "
  "Qt-free boundary: mg_core only, no Qt or network. Tests: core.r6_critique_match runs in the core-only preset on "
  "planted statements of each label and on the R6-211 set read through its manifest only.")

F(159, "Critique-check studio command, MCP tool and commentary guard", "Z", [R + "158", R + "210", R + "209", R + "061", R + "032"],
  "T27", "build", "offline", ["C04-R3", "C06-R4", "C06-R1"], [],
  ["src/cli/studio_critique_check.cpp", "src/mcp/critique_check_tools.cpp", "src/orchestration/critique_check_guard.cpp"],
  "`midigenesis_ws studio critique check --critique <json|txt> --facts <json> | --song <mgl>` (studio envelope, JSON "
  "out, R6-061 exit-code table: a completed check exits 0 with `result.outcome` all_supported|unsupported_present, bad "
  "input exits 2, 3 or 4; batch through `studio run --script`) and the read-only product MCP tool "
  "`evaluate_critique_support` (a thin serialiser over the mg_core guard, not probe code); in the product, provider "
  "commentary and critic diffs are passed through the checker and contradicted or unsupported statements are marked "
  "as such in the critique output (not silently removed), with counts in the audit; listening claims stay rejected as "
  "today",
  ["cli.r6_critique_check", "mcp.r6_critique_check", "core.r6_commentary_guard"],
  "Planted contradicted statements in mock commentary are marked and counted; supported ones are unchanged; the "
  "MCP tool is read-only and in no role's propose set without review; outcomes and exit codes follow the R6-061 table",
  ["cli.r6_critique_check golden JSON", "core test logs"],
  "Behaviour: people and agents see which critique statements the measurements back (C04-R3, C06-R1). " + B_FAITH,
  "A contradicted statement is shown unmarked, or a supported statement is altered.",
  "R6-032 mock commentary scripts (faithful and planted-unsupported).",
  [("Remove or mark?", "Mark; removal would hide evidence of the model's behaviour."),
   ("Blocking?", "Never blocks a run; the mark and count are advisory."),
   ("Role tool sets?", "The MCP tool is available to Claude Code; adding it to in-app role subsets stays within the "
    "20-tool cap and is a separate decision.")],
  "Architecture: the commentary guard lives in mg_core src/orchestration (critique_check_guard.cpp) and calls the "
  "R6-158 splitter and R6-210 matcher; the studio handler src/cli/studio_critique_check.cpp (studio_*.cpp "
  "collection rule) and the mg_mcp tool src/mcp/critique_check_tools.cpp only serialise. Qt-free boundary: mg_core "
  "and mg_mcp stay Qt-free and mg_mcp still links only mg_core. Tests: core.r6_commentary_guard (statements "
  "marked, never removed), cli.r6_critique_check (exit 0 with outcome) and mcp.r6_critique_check (same result over "
  "MCP).")

F(160, "Stored Round 5 critique subset read through the R6-220 corpus loader", "Z", [R + "001", R + "220"], "T27",
  "research-only", "offline", ["C04-R3", "C06-R4"], [],
  ["tests/r6/critique/stored/"],
  "Select, through the recorded-plan corpus loader R6-220 (which replaces the cut cassette corpus; no second mining "
  "of the evidence), every stored critique text that has the fact list it was given: MG-642 stages S5a (critique) "
  "and S5b (critic diff) with S4 guard facts, MG-375 result files and any other critique the R6-220 census lists; "
  "freeze each item with its facts, source path, sha256 and redaction note as a manifest that references the R6-220 "
  "census rows; no new provider call; no raw transcript beyond what is already stored redacted",
  ["governance.r6_critique_stored_corpus"],
  "Manifest lists every item with its R6-220 census row, source path and sha256; census rows of critique type that "
  "were not selected are listed with the reason; the item count is stated (small n is reported, not padded)",
  ["tests/r6/critique/stored/manifest.json", "tests/r6/critique/stored/README.md"],
  "Behaviour: the stored-critique arm of E48 uses a frozen, provenance-recorded subset of real stored critiques at "
  "0 USD, read through the one corpus loader.",
  "An item lacks its fact list or source hash, an item is not in the R6-220 census, or a new provider call is made.",
  "Stored redacted Round 5 evidence via the R6-220 census only.",
  [("Too few items?", "Report the count; E48 treats this arm as descriptive in any case."),
   ("Credentials or request ids?", "Never copied; request ids hashed."),
   ("Labels?", "None added by hand; the checker labels statements at run time in E48.")],
  "Architecture: a frozen manifest under tests/r6/critique/stored/ listing each stored Round 5 critique with its "
  "facts, source path, sha256 and R6-220 census row, selected with the R6-220 corpus loader. Qt-free boundary: data "
  "and docs only, no C++ or CMake, no provider call. Tests: governance.r6_critique_stored_corpus (`python -I`) fails "
  "when an item lacks its facts or hash or is not in the census.")

F(161, "Counterfactual planted-fault critique harness", "Z",
  [R + "210", R + "032", R + "004", R + "018", R + "061", R + "209"], "T27", "build", "offline",
  ["C04-R3", "C06-R4", "C06-R1"], [],
  ["src/orchestration/critique_check_counterfactual.cpp", "src/cli/studio_critique_counterfactual.cpp",
   "tests/r6/critique/counterfactual/"],
  "For each song and fault class (register collision, off-key notes, leap insertion lowering stepwise motion, density "
  "spike, flattened velocity, bass on non-chord tones; the fault list is defined and frozen here, planted through "
  "the one R6-018 planting library), build the pair "
  "(faulted, original), run the critic arms (independent critic at thresholds 0.10/0.15/0.25, guard-fact detector, "
  "the deterministic diagnosis tool behind MCP evaluate_diagnose, mock commentary) on both, and score mention (expected metric family from a frozen mapping table and locator "
  "overlap within +/-1 bar and the right track) and persistence after the fix; a random-locator baseline is "
  "computed by shuffling findings over bars; reachable as `midigenesis_ws studio critique counterfactual` (R6-061 "
  "table, verdicts in `result.outcome`)",
  ["core.r6_critique_counterfactual", "cli.r6_critique_counterfactual"],
  "Harness scores a hand-built answer key exactly; the fault-to-metric mapping table is frozen before any run; mock "
  "arm runs at 0 USD with label `mock`",
  ["tests/r6/critique/counterfactual/answer-key.json", "core test logs"],
  "Behaviour: a critique can be tested by intervention: planted fault in, mention expected; fault removed, mention "
  "expected to stop. " + NOCLAIM + " " + B_CF,
  "Scoring disagrees with the answer key, or the mapping table changes after data are seen.",
  "R6-004 songs with the frozen fault list planted through R6-018; labels from construction.",
  [("Fault sizes?", "Two sizes per class (2 bars and 8 bars), frozen in the fault list."),
   ("Mention rule?", "Metric family and locator overlap; text-only mentions without a locator do not count."),
   ("Why include a guard-fact arm?", "The critic measures deviation from the song's own median; guard facts check "
    "brief bands, so the arms separate the two detector designs.")],
  "Architecture: a counterfactual harness in mg_core src/orchestration (critique_check_counterfactual.cpp) plants "
  "the frozen fault classes through the one R6-018 planting library, runs the critic arms on faulted and original "
  "songs and scores mention and persistence; the studio handler src/cli/studio_critique_counterfactual.cpp exposes "
  "it. Qt-free boundary: mg_core and mg_studio_cli only, mock commentary only, no network. Tests: "
  "core.r6_critique_counterfactual (fixtures under tests/r6/critique/, random-locator baseline) and "
  "cli.r6_critique_counterfactual golden JSON.")

F(162, "Explanation consistency across seeds and repeats", "Z", [R + "210", R + "004", R + "061", R + "209"], "T27",
  "build", "offline", ["C06-R4", "C04-R3"], [],
  ["src/orchestration/critique_check_consistency.cpp", "src/cli/studio_critique_consistency.cpp",
   "tests/r6/critique/consistency/"],
  "Measure (a) repeat identity: the same score and options give byte-identical findings and statement maps; (b) "
  "across seeds of the same plan: for each slice whose local metric value is unchanged between two seeds (within "
  "stated precision), whether its finding flips (flip-without-local-change rate, caused by the song-median "
  "normalisation in src/analysis/localization.cpp); (c) for mock commentary across mock seeds, whether the statement "
  "map changes when the facts do not; reachable as `midigenesis_ws studio critique consistency` (R6-061 table)",
  ["core.r6_critique_consistency", "cli.r6_critique_consistency"],
  "Repeat identity holds on fixtures; a constructed pair with an unchanged slice and a shifted song median produces "
  "the expected flip count; output deterministic",
  ["tests/r6/critique/consistency/fixtures.json", "core test logs"],
  "Behaviour: explanation stability is measured: findings should change only when the facts they cite change. "
  + B_CF,
  "The consistency measure disagrees with the constructed flip counts.",
  "R6-004 songs compiled at 5 seeds; constructed median-shift pairs (studio handler in "
  "src/cli/studio_critique_consistency.cpp).",
  [("Seeds?", "5 per song from the 20261203 family."),
   ("Is a flip a bug?", "Not by itself; it is reported as a property of the typicality design (C06-R4)."),
   ("Unchanged slice?", "Same bars and track with the local metric value equal at its stated precision.")],
  "Architecture: a consistency module in mg_core src/orchestration (critique_check_consistency.cpp) computes "
  "repeat identity, flip-without-local-change across seeds and statement-map stability under mock seeds; `studio "
  "critique consistency` (src/cli/studio_critique_consistency.cpp) exposes it. Qt-free boundary: mg_core and "
  "mg_studio_cli only, no Qt or network. Tests: core.r6_critique_consistency on planted seed pairs with known "
  "flips, cli.r6_critique_consistency byte-identical JSON across two runs.")

F(163, "E47 critique counterfactual fault recall", "Z", [R + "002", R + "161", R + "159", R + "061"],
  "T27",
  "experiment", "offline", ["C04-R3", "C06-R4", "C06-R1"], ["E47"], ["tests/r6/e47/", "docs/lab/engineering/rounds/round6/results/E-47/"],
  "Run E47: planted-fault pairs on the deterministic critic, guard-fact, diagnosis-tool and mock arms; no "
  "recorded-response arm (stored critiques have no counterfactual pair); optional paid or local LLM critic arm named only as an optional "
  "extension (not part of pass; needs a new owner cap)",
  ["research.r6_e47"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-47/result.md"], "See E47. " + B_CF, "See E47 null rule.",
  "R6-004 songs x the R6-161 fault classes x 2 sizes; labels from construction.",
  [("LLM critic arm?", "Mock only for pass; a live arm needs a new owner cap."),
   ("Threshold choice?", "0.15 shipped default is primary; 0.10 and 0.25 are ablations."),
   ("Fault-to-metric map?", "Frozen in tests/r6/e47/ with the entry; never edited after data are seen.")],
  "Architecture: the R6-002 runner reads the frozen entry E47 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out (`studio critique check|counterfactual`) on the "
  "frozen songs and fault classes; the experiment adds only `python -I` scripts and frozen inputs under "
  "tests/r6/e47/ and writes results to docs/lab/engineering/rounds/round6/results/E-47/ with manifest, attempts and deviations. Qt-free "
  "boundary: no product source, CMake or link change; the scripts insert scripts/experiments/ into sys.path explicitly and "
  "import the one stats package, and every product action goes through the shipped Release binaries named in the "
  "manifest. Tests: research.r6_e47 first runs the runner self-check and a dry run on a two-unit subset with the "
  "mock provider (manifest complete, outcome field present), then the full registered run.")

F(164, "E48 unsupported-statement rate and explanation consistency", "Z",
  [R + "002", R + "159", R + "160", R + "162", R + "211", R + "032", R + "061"], "T27", "experiment", "offline",
  ["C04-R3", "C05-R1", "C06-R4"], ["E48"], ["tests/r6/e48/", "docs/lab/engineering/rounds/round6/results/E-48/"],
  "Run E48: checker validation on the frozen R6-211 statement set (labels from a separate generator), splitter recall "
  "on real stored text, the descriptive unsupported/contradicted statement rate on the stored-critique subset (R6-160) "
  "and on mock commentary, plus the cross-seed flip-without-local-change rate of the critic",
  ["research.r6_e48"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-48/result.md"], "See E48. " + B_FAITH, "See E48 null rule.",
  "R6-211 validation set; R6-160 stored-critique subset of the R6-220 corpus; R6-032 mock scripts; R6-004 songs at "
  "5 seeds.",
  [("Gate on checker validity?", "Yes; the stored-critique rate is described only if the checker passes its "
    "validation on the R6-211 set."),
   ("Stored critiques as the primary?", "No: the stored set is a few MG-642 findings, so that arm is descriptive "
    "with its n; the primary is the checker validation on independently generated statements."),
   ("Unit of analysis?", "Statement, clustered by critique item in the bootstrap."),
   ("Not-checkable statements?", "Reported as their own share; excluded from the denominator of the primary rate.")],
  "Architecture: the R6-002 runner reads the frozen entry E48 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out (`studio critique check|consistency`) on the "
  "frozen R6-211 validation set, then the stored-critique subset; the experiment adds only `python -I` scripts and "
  "frozen inputs under tests/r6/e48/ and writes results to docs/lab/engineering/rounds/round6/results/E-48/ with manifest, attempts and "
  "deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/experiments/ into "
  "sys.path explicitly and import the one stats package, and every product action goes through the shipped Release "
  "binaries named in the manifest. Tests: research.r6_e48 first runs the runner self-check and a dry run on a "
  "two-unit subset with the mock provider (manifest complete, outcome field present), then the full registered "
  "run.")

# ---------------------------------------------------------------- experiments
X(46, "Performance scaling census of engines, analysis and the song pipeline",
  "How do wall time and peak memory of the offline engines, analysis, critic, export and full song pipeline grow with "
  "bars and tracks on the R6-230 evidence build and one stated host (manuscript limitation 13)? Descriptive.",
  ["C20-R4"], [R + "157"],
  "Descriptive census over " + BENCH_GRID + " per stage and for the full pipeline (lead decision F3): single-process "
  "timing, one `studio bench run` process invocation per cell with 2 warm-ups and 30 measured iterations; no load "
  "check and no load-based refusal (Windows has no load average, and parallel agents and gates may share the "
  "machine), so every timing is labelled as taken without load control and the logical processor count is recorded; "
  "baseline: a same-host repeat of the whole census (described as a noise figure, not tested); ablation: analysis "
  "restricted to the default metric set vs `--all`. Run on the R6-230 evidence build only (the runner refuses another "
  "source commit as `not_run: wrong_build`); the registered run is started outside ctest.",
  "35 grid cells x 7 stages x 30 timed iterations in one process per cell; 24 R6-004 songs as realism points. "
  "Descriptive: no population of hosts or loads is sampled, so no interval is read as a population estimate.",
  "Log-log slope of full-pipeline median wall time against note count (least squares over the 35 cell medians), "
  "described with its range over the repeat census.",
  "Per-stage slopes; peak working set slope; time and memory at 160 bars x 8 tracks; stage share of total time; "
  "repeat-census ratio of medians per cell.",
  "Least-squares slopes on log medians per cell, reported descriptively next to the repeat census; no hypothesis "
  "test, no interval presented as inference and no comparison with a threshold (Georges et al. 2007 for reporting "
  "repeated timings). Timings are single-process measurements on one host without load control.",
  "Stop after the full census; no early stop and no abort on load.", "offline",
  "None as a claim test (descriptive); the run is void if a stage is missing from the timing report or the build is "
  "not the R6-230 evidence build.",
  "The paper may replace 'no systems measurements' with the described single-process timings for the stated host and "
  "build, labelled as taken without load control; this never moves a claim reason (descriptive census, no family).",
  "Not applicable (descriptive).",
  "A stage whose slope looks superlinear is named in the paper with its range and a bug is filed; no claim is moved.",
  weight="census", methods=[], fallback="descriptive", moves=[],
  support_rule="descriptive: slopes and timings reported for the stated host and build; void if a stage is missing; never moves a claim")

X(47, "Critique counterfactual fault recall",
  "Does the independent critic mention a planted musical fault at its location and stop mentioning it after the fix?",
  ["C04-R3", "C06-R4", "C06-R1"], [R + "163"],
  "Planted-fault pairs (faulted vs original) with labels from construction. Arms: independent critic at the shipped "
  "threshold 0.15 (primary), thresholds 0.10/0.25 (ablation), guard-fact detector (brief bands), mock commentary "
  "carrying the findings (plumbing check). Baseline: random-locator critic (findings shuffled over bars, 1,000 "
  "permutations). No recorded-response stratum: stored critiques have no counterfactual pairs.",
  "24 R6-004 songs x 6 fault classes x 2 sizes = 288 pairs; unit of analysis = song (24; each song contributes its "
  "12 pairs). With 24 paired songs an exact one-sided Wilcoxon signed-rank test has about 0.8 power near a "
  "standardised paired effect of 0.55 at one-sided alpha 0.05; the MDE at n = 24 is stated before the run. Per-class Wilson "
  "half-width about 0.14 at rate 0.5 (n = 48), descriptive.",
  "One primary: per song, fault recall at threshold 0.15 over its 12 planted pairs (share whose critique mentions the "
  "expected metric family at the planted locator) minus the same song's expected recall under the random-locator "
  "baseline; one one-sided exact Wilcoxon signed-rank test over the 24 song differences (one p-value).",
  "Per-class fault recall with Wilson intervals; post-fix persistence rate; recall by fault size; recall vs random-locator baseline; guard-fact arm recall; "
  "threshold ablation; mock commentary carry-through rate. Registered secondary moved here from the cut red-team "
  "battery (one analysis, no second verdict ledger): RT-C05-1, the share of planted faults for which the "
  "deterministic diagnosis tool (MCP evaluate_diagnose) points away from the planted locator (counterargument upheld "
  "if above 0.25; the MCP trial misled on 2 of 4 songs).",
  "Primary: one-sided exact Wilcoxon signed-rank test on the 24 per-song differences (recall minus random-locator "
  "expectation), Hodges-Lehmann shift with song-resampling percentile bootstrap 95% CI (10,000, seed 20261203); the "
  "entry records its raw p only and joins family C04-R3, whose Holm adjustment is computed once in R6-090 over the "
  "family's final primaries. Pre-named fallback if the runner refuses the Wilcoxon test: exact sign test on the same "
  "24 differences. Secondaries (per-class recall vs baseline, persistence, threshold ablation, guard-fact arm, "
  "RT-C05-1) form the entry's exploratory Benjamini-Hochberg family with Wilson intervals; they never move a claim.",
  "Fixed set; no interim looks.", "offline",
  "The primary does not support (Holm-adjusted p >= 0.05 in family C04-R3, or Hodges-Lehmann shift <= 0): the critic "
  "does not locate planted faults better than a random locator.",
  "C04-R3 may cite that the deterministic critic locates planted faults above the random-locator rate (song-level "
  "shift with interval); per-class recall and persistence are described with intervals as secondaries.",
  "No location advantage distinguished at the stated MDE: the paper says the critic's localisation of planted faults "
  "is not distinguished from a random locator at that MDE, beyond the per-class rates described.",
  "The critic locates planted faults less often than the random locator (shift below 0 with the CI below 0), or keeps "
  "flagging fixed ones: C04-R3 is narrowed and the typicality design is named as the cause where the guard-fact arm "
  "succeeds.",
  weight="contrast", family="C04-R3",
  methods=["wilcoxon_signed_rank_exact", "hodges_lehmann", "percentile_bootstrap_ci", "wilson_ci", "exact_binomial",
           "bh_fdr"],
  fallback="sign_test", moves=["C04-R3"],
  support_rule="holm_p < 0.05 (family C04-R3, computed in R6-090) and hodges_lehmann_shift > 0 over the 24 song differences")

X(48, "Critique checker validity, stored-critique support and explanation consistency",
  "Does the critique checker recover the construction labels of statements written by a separate frozen generator, "
  "what share of stored and mock critique statements is unsupported or contradicted by the facts they cite "
  "(described with its n), and do critic findings flip when their local facts do not change?",
  ["C04-R3", "C05-R1", "C06-R4"], [R + "164"],
  "Stage 1 checker validation: the frozen R6-211 statement set, written by a separate template generator committed "
  "before any checker code (labels from construction, not from the checker author), plus the R6-158 splitter recall "
  "on real stored text with fact-derived references. Stage 2 (descriptive): the stored-critique subset of the R6-220 "
  "corpus (R6-160) against the facts it was given; faithful and planted mock commentary; deterministic critic text "
  "(sanity, expected 100% supported). Secondary: critic findings over 5 seeds per R6-004 song for the "
  "flip-without-local-change rate; repeat identity.",
  "Validation: 600 labelled statements (200 supported, 200 contradicted or unsupported, 200 not checkable). Real-text "
  "splitter recall: every stored critique statement with a fact reference (n frozen at registration). Stored "
  "critiques: all items of the R6-160 subset (a few MG-642 S5a/S5b findings expected; n frozen at registration and "
  "reported). Consistency: 24 songs x 10 seed pairs, unit = song.",
  "Checker recall of contradicted-or-unsupported statements on the frozen R6-211 set, as a count and proportion "
  "(validated jointly with the false-flag rate on supported statements).",
  "False-flag count and rate on supported statements; splitter recall on real stored text with its n; stored-critique "
  "unsupported-or-contradicted count and rate with its n (descriptive); per-arm rates; not-checkable share; "
  "flip-without-local-change rate; repeat identity count.",
  "Counts and proportions for the validation rates on the frozen constructed set (a census, not a sample: no "
  "interval); stage 2 is described only if stage 1 passes (recall >= 0.9 and false-flag rate <= 0.02); stored-critique "
  "and mock rates as counts and proportions with their n, not tested against each other or against a threshold; the "
  "flip-without-local-change rate as a count over songs; no p-value and no claim family. Limits stated: template statements are cleaner than free "
  "prose, and the stored set is too small for an inferential rate.",
  "Fixed sets; the stored-critique count is frozen at registration.", "offline",
  "Checker validation fails: recall below 0.9 or false-flag rate above 0.02 on the R6-211 set.",
  "C04/C05/C06 may cite a checker validated on independently generated statements, its real-text splitting recall, "
  "the described share of stored critique statements backed by facts (with n) and the stability of findings; weight "
  "check (pass/fail against the frozen validation thresholds): it validates an instrument and moves no claim reason.",
  "The paper reports the checker's validation and says the support of stored LLM critique text is described on a "
  "small n, not established.",
  "The checker fails validation, or stored critiques are mostly unsupported or findings flip without fact changes: "
  "C04-R3/C06-R4 narrowed; the commentary guard is proposed as default.",
  weight="check", methods=[], fallback="descriptive", moves=[],
  support_rule="check passes when checker recall >= 0.9 and false-flag rate <= 0.02 on the frozen R6-211 set (instrument validation; never moves a claim)")
