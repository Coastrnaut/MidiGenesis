"""Round 6 design block A6: performance and cost model (phase Y, theme T26) and critique faithfulness (phase Z, T27).

Feature ids R6-151..R6-164, experiments E45..E48. Research basis verified on 2026-12-03 (Crossref API for DOIs,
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
scripts/performance_gate.py with docs/round3/performance/gate-manifest.json and tests/perf/ (MG-551 studio GUI gate:
paint/edit/save/open journeys, not engines or the song pipeline), .autonomy/evidence/real-runs-20261201/spend.jsonl
(1,471 dispatch and 1,470 result lines, with input_upper_estimate, max_tokens, worst_usd, reported tokens, wall_ms and
charged_usd), .autonomy/evidence/MG-642/real-song/ (wire-claude.jsonl, stages S4 guard facts, S5a critique and S5b
critic diff citing facts F1..Fn), .autonomy/evidence/MG-375/*/result.json, src/orchestration/independent_critic.cpp
(deterministic localized findings, provider commentary rejected only when it claims listening),
src/analysis/localization.cpp (deviation from the song's own median), src/orchestration/critique_iteration.cpp,
src/orchestration/prompt_kit.cpp, tests/tools/real_validation.cpp.
Does not duplicate: R6-043 (adds the latency, cache and runtime fields to the audit; this block consumes them),
R6-045 (worst-case plan precheck and cap-hit counters stay the gate; the forecast here is an expected-value estimate),
R6-046/E13 (cap-hit and refusal census), R6-036 (seeded-fault set, reused for counterfactual critiques),
R6-032 (mock provider), R6-108 (the single Round 5 cassette corpus, which R6-160 reads instead of re-mining).
New files: src/ai/cost_model*.cpp, include/midigenesis/ai/cost_model*.h, src/orchestration/critique_check*.cpp,
include/midigenesis/orchestration/critique_check*.h, src/cli/studio_bench.cpp, src/cli/studio_cost_*.cpp,
src/cli/studio_critique_*.cpp, src/mcp/critique_check_tools.cpp (a read-only product MCP tool over mg_core, not a
probe), scripts/r6/bench/, tests/r6/bench/, tests/r6/critique/. Review fixes: every CLI front end is a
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
    "Y": "Round 6 performance and cost model",
    "Z": "Round 6 critique faithfulness",
})
THEMES.update({
    "T26": "Performance, latency and cost model",
    "T27": "Critique and explanation faithfulness",
})

B_BENCH = ("Basis: Georges et al. 2007, doi:10.1145/1297027.1297033; Kalibera & Jones 2013, "
           "doi:10.1145/2464157.2464160")
B_CI = ("Basis: Laaber & Leitner 2018, doi:10.1145/3196398.3196407; Daly et al. 2020, "
        "doi:10.1145/3358960.3375791")
B_FC = ("Basis: Hyndman & Koehler 2006, doi:10.1016/j.ijforecast.2006.03.001; Chen, Zaharia & Zou, FrugalGPT, "
        "arXiv:2305.05176")
B_FAITH = ("Basis: Jacovi & Goldberg 2020, doi:10.18653/v1/2020.acl-main.386; Min et al. 2023 (FActScore), "
           "doi:10.18653/v1/2023.emnlp-main.741")
B_CF = ("Basis: Atanasova et al. 2023, doi:10.18653/v1/2023.acl-short.25; Lanham et al. 2023, arXiv:2307.13702; "
        "Turpin et al. 2023, arXiv:2305.04388")
LEDGER = ".autonomy/evidence/real-runs-20261201/spend.jsonl"
NOCLAIM = ("Construct stated narrowly: support of critique statements by measured facts and sensitivity to planted "
           "counterfactuals, not faithfulness to model internals (Jacovi & Goldberg) and not musical judgement.")
BENCH_GRID = "bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16}"

th("T26", "C11-R3, C12-R1, C12-R2, C20-R4 (and manuscript limitation 13: no systems measurements)",
   "A cost and token model fitted on the recorded Round 5 ledger predicts held-out per-call USD better than the naive "
   "and worst-case rules with calibrated intervals (E45), and the offline pipeline scales near-linearly in notes with "
   "budgets that CI enforces (E46).",
   "E45: per-call MAPE not lower than the naive per-call mean (Holm-adjusted bootstrap CI of the difference includes "
   "0) or 80% interval coverage outside 0.70..0.90; E46: lower CI bound of the full-pipeline log-log slope above 1.2.",
   "Worst-case reservation rule (shipped preflight), naive per-call mean and max_tokens-based rule; leave-one-target-out "
   "and time-ordered splits; per-stage scaling sweeps; same-host repeat as noise floor.",
   OFF, "The paper cites caps, shares and reservation but never measures whether spend or duration can be forecast, "
   "records no per-call latency, and reports no systems measurements beyond command wall time.",
   "Support: C11/C12 cite a calibrated forecast with its error and C20 cites a measured scaling census on one stated "
   "host. Null: forecast error not distinguished from the naive rule; caps stay fixed defaults. Contrary: the model is "
   "worse than the naive rule or a stage is superlinear; reported, the forecast is not shipped as guidance and a bug "
   "is filed.")
th("T27", "C04-R3, C05-R1, C06-R1, C06-R4",
   "Critique statements can be mapped to measured metric facts and locators; the independent critic mentions planted "
   "faults and stops after the fix (E47); the checker recovers the labels of statements from a separate frozen "
   "generator, stored and mock LLM critiques carry a described unsupported-statement rate with its n, and findings are "
   "stable when local facts are unchanged (E48).",
   "E47: recall below 0.5 for a covered fault class or post-fix persistence upper bound above 0.2; E48: checker "
   "validation fails on the independently generated R6-211 set (recall of unsupported or contradicted statements below "
   "0.9 or false-flag upper bound above 0.05).",
   "Random-locator baseline; flag-threshold ablation (0.10/0.15/0.25); guard-fact detector arm; faithful vs planted-"
   "unsupported mock scripts; a separate frozen statement generator (R6-211) for checker validation; stored Round 5 "
   "critiques from the R6-108 corpus, described with their n.",
   OFF, "The paper says LLM critic roles add nothing claimed beyond deterministic analyzers, yet no check verifies that "
   "critique text matches measurements, and the deterministic critic misled on 2 of 4 songs in the MCP trial.",
   "Support: C04/C06 cite measured fault recall and an unsupported-statement rate with intervals. Null: rates reported "
   "with wide intervals and the claim says support is unmeasured beyond literal facts. Contrary: the critic misses "
   "planted faults or LLM critiques are mostly unsupported; C04-R3/C06-R4 are narrowed and the guard is made default.")

# ---------------------------------------------------------------- Y performance and cost model
F(151, "Headless performance benchmark suite for engines, analysis and the song pipeline", "Y",
  [R + "001", R + "004", R + "005", R + "061"], "T26", "build", "offline", [], [],
  ["src/cli/studio_bench.cpp", "scripts/r6/bench/", "tests/r6/bench/"],
  "Ship `midigenesis_ws studio bench run` (studio envelope, JSON out, R6-061 exit-code table: a completed benchmark "
  "exits 0 with `result.outcome` ok|stage_failed and the failed stage named, bad input exits 2 or 5; batch through "
  "`studio run --script`): "
  "times each registered engine, `mgl compile`, `analyze --all`, the independent critic, SMF and MusicXML export and "
  "the offline full-song pipeline (brief, offline parser plan, compile, analyze, export) on deterministic synthetic "
  "songs over " + BENCH_GRID + "; per cell 2 warm-up and 10 measured iterations in each of 3 process invocations; "
  "reports median, p95, bootstrap CI of the median, note count, peak working set and host metadata (CPU, cores, RAM, "
  "OS, compiler full version, build type, load average) without personal paths",
  ["cli.r6_bench_smoke", "governance.r6_bench_report_schema"],
  "Smoke run on the small grid corner produces a schema-valid report with every stage, host metadata and "
  "invocation-level medians; a Debug build or a loaded host is labelled, never compared silently; no personal path in "
  "the report",
  ["tests/r6/bench/smoke-report.json", "docs/round6/bench/schema.md"],
  "Behaviour: engine, analysis and pipeline cost is measurable from the shipped CLI with repeated, invocation-aware "
  "timings (answers manuscript limitation 13, no systems measurements). " + B_BENCH,
  "A stage is missing from the report, a single-iteration timing is reported as a result, or host metadata is absent.",
  "Synthetic songs generated by seed (20261203 family) at each grid cell, plus the 24 " + FIX + " for realism checks.",
  [("Why invocation-level repeats?", "Kalibera & Jones: variance arises between process runs, so 3 invocations x 10 "
    "iterations with 2 warm-ups; counts are configurable but recorded."),
   ("Memory measurement?", "Peak working set via the Windows process API in the studio handler only; mg_core stays "
    "free of OS and Qt calls."),
   ("GUI timings?", "Out of scope; the MG-551 studio gate (scripts/performance_gate.py) keeps GUI journeys."),
   ("Clock?", "std::chrono::steady_clock in the CLI; core functions are timed from outside, never instrumented with "
    "global state.")],
  "Architecture: studio handler (src/cli/studio_bench.cpp in mg_studio_cli, Qt-free) calls mg_core entry points "
  "directly and serialises JSON; peak working set read through the Windows process API in that handler only; Python "
  "under scripts/r6/bench/ (`python -I`) validates reports and aggregates; mg_core (Qt-free) is unchanged.")

F(152, "Performance regression budgets in CI", "Y", [R + "151"], "T26", "build", "offline", [], [],
  ["scripts/r6/bench/budget_check.py", "docs/round6/bench/budgets.json", "tests/r6/bench/budget_fixtures/"],
  "Budgets per stage as host-independent scaling ratios (time at 256 bars / time at 32 bars, time at 16 tracks / 1 "
  "track) plus same-host absolute p95 and peak-memory budgets; regression = lower bound of the bootstrap 95% CI of the "
  "ratio of medians (candidate/baseline) above 1.10 on the same host class, or a scaling ratio above its budget; a "
  "different host is labelled and only scaling ratios apply; an advisory change-point report over the stored CI history",
  ["governance.r6_bench_budget_selftest", "cli.r6_bench_budget"],
  "Self-test: a planted 1.3x slowdown and a planted quadratic stage are flagged; pure noise fixtures (same "
  "distribution) are not flagged in 100 seeded trials more than 5 times; the CI smoke budget runs within 5 minutes",
  ["tests/r6/bench/budget_fixtures/selftest.json", ".autonomy/evidence/<MG>/bench-budget-selftest.json"],
  "Behaviour: a pipeline slowdown or a complexity regression fails CI with a stated statistical rule rather than a "
  "single-run threshold. " + B_CI + "; " + B_BENCH,
  "A planted regression passes, or noise fixtures are flagged more often than the stated false-alarm rate.",
  "Synthetic timing fixtures with known distributions (no music); budgets derived from the E46 census.",
  [("Which budgets gate CI?", "Scaling ratios only (host-independent); absolute budgets gate only same-host runs "
    "and are advisory on hosted runners."),
   ("Change-point detection?", "Advisory report only (Daly et al. 2020 style) over stored history; it never fails CI "
    "by itself."),
   ("Budget source?", "Initial budgets from the E46 census plus 25% headroom, recorded with the census manifest hash."),
   ("Relation to MG-551?", "Separate manifest; the GUI gate is unchanged.")],
  "Architecture: a `python -I` standard-library checker (scripts/r6/bench/budget_check.py) compares bench results "
  "with docs/round6/bench/budgets.json using scaling ratios and same-host bootstrap ratio-of-medians bounds from "
  "the one stats package, plus an advisory change-point report. Qt-free boundary: script plus ctest registration "
  "only, no C++ change. Tests: governance.r6_bench_budget_selftest on synthetic timing fixtures with known "
  "regressions; cli.r6_bench_budget runs it on a real `studio bench run` output.")

F(153, "Token and cost model with ledger import", "Y", [R + "001", R + "043", R + "061"], "T26", "build", "offline",
  ["C11-R3", "C12-R1"], [],
  ["src/ai/cost_model.cpp", "src/ai/cost_model_ledger.cpp", "include/midigenesis/ai/cost_model.h",
   "src/cli/studio_cost_calibrate.cpp", "tests/r6/bench/cost_model/"],
  "A Qt-free cost model in src/ai: call classes keyed by provider, model, stage or role, tool use, effort and "
  "max_tokens; input tokens predicted from the request size with a calibrated tokens-per-character factor (instead "
  "of the pessimistic ceil(chars/2) bound, which stays the reservation rule); output tokens from per-class empirical "
  "quantiles truncated at max_tokens with a cap-hit probability; USD only from a user price table (no shipped prices; "
  "unknown price means unknown, never zero); `midigenesis_ws studio cost calibrate --ledger <jsonl>` imports spend-ledger "
  "dispatch/result pairs and audit exports (R6-043), excludes outcome-unknown sends as a counted category and writes "
  "a model file; request ids are hashed, no prompt text is read",
  ["core.r6_cost_model", "core.r6_cost_model_ledger_import", "cli.r6_cost_calibrate"],
  "Ledger import pairs every dispatch with its result or labels it unpaired; a fitted model reproduces hand-computed "
  "quantiles on a fixture ledger; missing prices yield `unknown`; the model file carries the ledger sha256 and fit "
  "date; no prompt text or raw request id in the model file",
  ["tests/r6/bench/cost_model/fixture-ledger.jsonl", "cli.r6_cost_calibrate golden JSON"],
  "Behaviour: per-call tokens and USD can be predicted from recorded history with stated uncertainty (C11-R3, "
  "C12-R1). " + B_FC,
  "A prediction lacks its interval, an unknown price yields a number, or the importer silently drops ledger lines.",
  "A synthetic fixture ledger with hand-computed quantiles; the real Round 5 ledger is used only by E45.",
  [("Which ledger format?", "The real_validation spend ledger (" + LEDGER + ") and the R6-043 audit export; both "
    "documented in docs/round6/contracts/cost-model.md."),
   ("Prices?", "User-entered table as in budget.h; experiments use a frozen price file citing the recorded source."),
   ("Distribution model?", "Empirical quantiles per class with a pooled fallback when a class has fewer than 20 "
    "calls; the fallback is labelled in every prediction."),
   ("Does it change caps?", "No; reservation and caps keep the worst-case rule; R6-154 only suggests.")],
  "Architecture: mg_core src/ai (Qt-free, no network, no file watching) holds the model and importer; the CLI reads "
  "files and prints JSON (src/cli/studio_cost_calibrate.cpp, R6-061 table); the GUI cost panel is unchanged in this "
  "feature.")

F(154, "Run forecast before dispatch and cap suggestions", "Y", [R + "153", R + "155", R + "045", R + "047", R + "061"], "T26", "build", "offline",
  ["C12-R1", "C12-R2"], [],
  ["src/ai/cost_model_forecast.cpp", "include/midigenesis/ai/cost_model_forecast.h",
   "src/cli/studio_cost_forecast.cpp", "tests/r6/bench/forecast/"],
  "`midigenesis_ws studio cost forecast --plan <run.json> --model <model.json> [--prices <file>]` and the same call before "
  "consent in the studio flows: from the planned stages, roles, rounds, repair turns and max_tokens it predicts "
  "calls, tokens, USD and wall time as median and 80%/95% intervals (seeded Monte Carlo, 10,000 draws, seed "
  "20261203) next to the existing worst case; suggests a per-class max_tokens from the output distribution (p99 plus "
  "margin) with its predicted cap-hit rate; the forecast is stored in the run manifest for later calibration; it "
  "never replaces the hard cap, never dispatches and never contacts a provider",
  ["core.r6_cost_forecast", "core.r6_cap_suggestion", "cli.r6_cost_forecast"],
  "Forecast intervals contain the fixture truth at the stated rate in a seeded simulation; worst case is always "
  "printed and is never below the forecast upper bound; a plan with an unknown class is labelled; zero network calls "
  "(R6-047 loopback check passes)",
  ["tests/r6/bench/forecast/simulation-report.json"],
  "Behaviour: the person sees expected spend and duration with intervals before a run, and caps can be set from "
  "measured output-length distributions instead of fixed defaults (C12-R1, C12-R2). " + B_FC,
  "The forecast is shown without the worst case, a cap is changed automatically, or the forecast contacts a provider.",
  "Simulated ledgers drawn from known distributions; plans from the MG-642 stage table and R6-004 briefs.",
  [("Applied automatically?", "No; suggestions are shown and recorded; the person applies them."),
   ("Relation to R6-045?", "R6-045's worst-case share precheck stays the gate; this adds an expected-value view."),
   ("Repair-turn probability?", "Taken from the history per class; unknown when the class has no history."),
   ("Duration?", "From the R6-155 latency model; unknown when no latency history exists.")],
  "Architecture: forecast functions in mg_core src/ai (cost_model_forecast.h/.cpp: seeded Monte Carlo over the "
  "R6-153 model and the R6-155 latency model) with a thin studio handler src/cli/studio_cost_forecast.cpp; the "
  "studio shows the result as text in the existing cost/token view. Qt-free boundary: core code has no Qt, network "
  "or clock read; the handler is in mg_studio_cli. Tests: core.r6_cost_forecast (interval coverage in a seeded "
  "simulation, worst case never below the upper bound), core.r6_cap_suggestion and cli.r6_cost_forecast (golden "
  "JSON, zero network calls).")

F(155, "Per-call latency model from audit and ledger records", "Y", [R + "043", R + "153", R + "032", R + "061"], "T26", "build",
  "offline", ["C11-R3"], [],
  ["src/ai/cost_model_latency.cpp", "include/midigenesis/ai/cost_model_latency.h", "src/cli/studio_cost_latency.cpp",
   "tests/r6/bench/latency/"],
  "Consume the per-call latency fields added by R6-043 (and wall_ms from the spend ledger) to report per-configuration "
  "latency quantiles and a per-class linear model latency = a + b x output tokens with bootstrap CI, labelled as "
  "provider-dependent observations with the stated configuration (provider, model, runtime, precision, hardware for "
  "local arms); `midigenesis_ws studio cost latency --audit <jsonl>` prints the table; feeds wall-time forecasts in R6-154",
  ["core.r6_latency_model", "cli.r6_cost_latency"],
  "Latency table reproduces hand-computed quantiles and coefficients on fixtures; rows without a configuration field "
  "are labelled incomplete; mock-provider latency is labelled `mock` and never pooled with real records",
  ["tests/r6/bench/latency/fixture-audit.jsonl", "cli.r6_cost_latency golden JSON"],
  "Behaviour: per-call latency is recorded and summarised per stated configuration, closing the C11-R3 gap the "
  "manuscript (Section 3.4) concedes. " + B_FC,
  "Latency from mock calls is pooled with real calls, or a row lacks its configuration label.",
  "Fixture audit exports with known latencies; R6-032 mock latency scripts.",
  [("Interleaved repeated-run latency study?", "Not here (needs live calls); an optional extension (not part of "
    "pass; needs a new owner cap)."),
   ("Time to first token?", "Reported when R6-043 records it for streaming calls; otherwise total only."),
   ("Outliers?", "Kept; medians and quantiles reported, no trimming.")],
  "Architecture: a latency model in mg_core src/ai (cost_model_latency.h/.cpp) reads the R6-043 audit export and "
  "the ledger's wall_ms and fits per-configuration quantiles and a per-class linear model with bootstrap CI; "
  "`studio cost latency` (src/cli/studio_cost_latency.cpp) prints the table. Qt-free boundary: mg_core with no "
  "clock reads, Qt or network. Tests: core.r6_latency_model on fixture exports with known latencies (mock rows "
  "never pooled) and cli.r6_cost_latency golden JSON.")

F(156, "E45 cost model calibration against the Round 5 ledger", "Y",
  [R + "002", R + "108", R + "153", R + "155", R + "061"], "T26", "experiment", "offline",
  ["C11-R3", "C12-R1", "C12-R2"], ["E45"], ["tests/r6/e45/", "docs/round6/results/E-45/"],
  "Run E45 observationally on " + LEDGER + " and the MG-642 wire logs (0 USD, no provider contacted), reading every "
  "record through the shared R6-108 census loader (scripts/r6/census/loader.py), the same loader E13 uses, so both "
  "entries see the same deduplicated record set",
  ["research.r6_e45"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-45/result.md"], "See E45. " + B_FC, "See E45 null rule.",
  "Round 5 spend ledger and MG-642 wire-claude.jsonl (deduplicated by request id); frozen price file citing the "
  "recorded official price source.",
  [("New calls?", "None; observational only."),
   ("Split unit?", "Target (campaign) for leave-one-out; dispatch UTC for the time-ordered secondary."),
   ("Outcome-unknown sends?", "Excluded from accuracy, counted and listed in attempts.jsonl."),
   ("Why the census loader?", "One reader of stored Round 5 records (review finding 11): the loader yields the ledger "
    "and wire-log rows with their census grade and source hash, deduplicated by hashed request id, so E13 and E45 "
    "cannot disagree on which calls exist.")],
  "Architecture: the R6-002 runner reads the frozen entry E45 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out (`studio cost calibrate|forecast|latency`) on "
  "records read through the shared R6-108 census loader; the experiment adds only `python -I` scripts and frozen "
  "inputs under tests/r6/e45/ and writes results to docs/round6/results/E-45/ with manifest, attempts and "
  "deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into "
  "sys.path explicitly and import the one stats package, and every product action goes through the shipped Release "
  "binaries named in the manifest. Tests: research.r6_e45 first runs the runner self-check and a dry run on a "
  "two-unit subset with the mock provider (manifest complete, outcome field present), then the full registered "
  "run.")

F(157, "E46 performance scaling census", "Y", [R + "002", R + "003", R + "152", R + "061"], "T26", "experiment", "offline",
  ["C20-R4"], ["E46"], ["tests/r6/e46/", "docs/round6/results/E-46/"],
  "Run E46: full-pipeline and per-stage scaling over " + BENCH_GRID + " on one pinned Release build and one stated "
  "host; optional second-host arm (not part of pass; needs owner hardware)",
  ["research.r6_e46"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-46/result.md"], "See E46. " + B_BENCH, "See E46 null rule.",
  "Synthetic seeded songs per grid cell; the 24 R6-004 songs as realism points.",
  [("Host?", "The engineering machine, metadata recorded; results are per host."),
   ("Load control?", "Runs refused when load is above 0.5 at start; logged as deviation if load rises mid-run."),
   ("Build?", "Release only, pinned by sha256 with compiler full version and flags (R6-003); Debug is never timed.")],
  "Architecture: the R6-002 runner reads the frozen entry E46 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out (`studio bench run`) over the frozen grid, with "
  "the host load check before each cell; the experiment adds only `python -I` scripts and frozen inputs under "
  "tests/r6/e46/ and writes results to docs/round6/results/E-46/ with manifest, attempts and deviations. Qt-free "
  "boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and "
  "import the one stats package, and every product action goes through the shipped Release binaries named in the "
  "manifest. Tests: research.r6_e46 first runs the runner self-check and a dry run on a two-unit subset with the "
  "mock provider (manifest complete, outcome field present), then the full registered run.")

# ---------------------------------------------------------------- Z critique faithfulness
F(211, "Frozen critique statement generator for checker validation", "Z", [R + "004", R + "069"], "T27",
  "research-only", "offline", ["C04-R3", "C06-R4"], [],
  ["scripts/r6/critique_statements/generate.py", "scripts/r6/critique_statements/templates.json",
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
   ("Language?", "English; `python -I`, standard library only, explicit sys.path insert for scripts/r6/.")],
  "Architecture: a `python -I` standard-library generator (scripts/r6/critique_statements/generate.py with "
  "templates.json) writes the 600-statement E48 validation set from measured facts of the R6-004 songs and a "
  "sha256 manifest, frozen before any checker code exists. Qt-free boundary: no C++ or CMake; facts come from "
  "`studio analyze --all` output files. Tests: governance.r6_critique_validation_set checks byte-identical "
  "regeneration, class counts and that every statement carries its construction label.")

F(158, "Critique statement splitter with a recall test on real stored text", "Z", [R + "001", R + "108", R + "211"], "T27",
  "build", "offline", ["C04-R3", "C06-R4", "C05-R1"], [],
  ["src/orchestration/critique_check.cpp", "include/midigenesis/orchestration/critique_check.h",
   "tests/r6/critique/splitter/"],
  "Split from the former single checker (review finding 14): a deterministic rule-based splitter that turns critique "
  "text (independent-critic findings, provider commentary, S5a-style findings with facts F1..Fn, MGL critic-diff "
  "`expected` claims, specialist critique turns) into atomic statements with their parts (numeric claim, metric or "
  "alias, locator: bar, section, track, note id; direction: too high/low, rises/falls) and marks taste, advice and "
  "listening claims as not checkable; it does not decide support (the fact matcher is R6-210). Its own recall test "
  "runs on real stored text: the MG-642 S5a/S5b critiques and any MG-286/MG-375 commentary in the R6-108 corpus, "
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
  "R6-211 validation set (read through its manifest only); stored Round 5 critiques from the R6-108 corpus.",
  [("LLM-based statement splitting?", "No; deterministic rules only, so the splitter is not itself an unsound judge."),
   ("Language?", "English critique text; other languages are reported as not checkable."),
   ("Real-text references?", "Derived by a script from the fact ids each stored critique cites; statements without a "
    "fact id are counted as `no reference` and reported, never labelled by hand.")],
  "Architecture: a deterministic rule-based splitter in mg_core src/orchestration (critique_check.h/.cpp) that "
  "turns critique text into atomic statements with numeric claim, metric alias, locator and direction, reusing the "
  "analysis registry ids and the independent-critic finding schema. Qt-free boundary: mg_core only, no Qt or "
  "network. Tests: core.r6_critique_splitter on the R6-211 set and core.r6_critique_splitter_real_recall on the "
  "stored MG-642 critiques read through the R6-108 corpus.")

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

F(160, "Stored Round 5 critique subset of the R6-108 corpus", "Z", [R + "001", R + "108"], "T27", "research-only",
  "offline", ["C04-R3", "C06-R4"], [],
  ["tests/r6/critique/replay/"],
  "Select from the single Round 5 corpus built by R6-108 (its census and cassettes; review finding 4: no second "
  "mining of the evidence) every stored critique text that has the fact list it was given: MG-642 stages S5a "
  "(critique) and S5b (critic diff) with S4 guard facts, MG-375 result files and any other critique the census lists; "
  "freeze each item with its facts, source path, sha256 and redaction note as a manifest that references the R6-108 "
  "census rows; no new provider call; no raw transcript beyond what is already stored redacted",
  ["governance.r6_critique_replay_corpus"],
  "Manifest lists every item with its R6-108 census row, source path and sha256; census rows of critique type that "
  "were not selected are listed with the reason; the item count is stated (small n is reported, not padded)",
  ["tests/r6/critique/replay/manifest.json", "tests/r6/critique/replay/README.md"],
  "Behaviour: the stored-critique arm of E48 uses a frozen, provenance-recorded subset of real stored critiques at "
  "0 USD, from the one Round 5 corpus.",
  "An item lacks its fact list or source hash, an item is not in the R6-108 census, or a new provider call is made.",
  "Stored redacted Round 5 evidence via the R6-108 census only.",
  [("Too few items?", "Report the count; E48 treats this arm as descriptive in any case."),
   ("Credentials or request ids?", "Never copied; request ids hashed (as in the R6-108 cassettes)."),
   ("Labels?", "None added by hand; the checker labels statements at run time in E48.")],
  "Architecture: a frozen manifest under tests/r6/critique/replay/ listing each stored Round 5 critique with its "
  "facts, source path, sha256 and R6-108 census row, selected with the shared census loader "
  "(scripts/r6/census/loader.py). Qt-free boundary: data and docs only, no C++ or CMake, no provider call. Tests: "
  "governance.r6_critique_replay_corpus (`python -I`) fails when an item lacks its facts or hash or is not in the "
  "census.")

F(161, "Counterfactual planted-fault critique harness", "Z",
  [R + "210", R + "036", R + "032", R + "004", R + "018", R + "061", R + "209"], "T27", "build", "offline",
  ["C04-R3", "C06-R4", "C06-R1"], [],
  ["src/orchestration/critique_check_counterfactual.cpp", "src/cli/studio_critique_counterfactual.cpp",
   "tests/r6/critique/counterfactual/"],
  "For each song and fault class (register collision, off-key notes, leap insertion lowering stepwise motion, density "
  "spike, flattened velocity, bass on non-chord tones; reusing the R6-036 seeded-fault definitions, planted through "
  "the one R6-018 planting library), build the pair "
  "(faulted, original), run the critic arms (independent critic at thresholds 0.10/0.15/0.25, guard-fact detector, "
  "mock commentary) on both, and score mention (expected metric family from a frozen mapping table and locator "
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
  "R6-004 songs with R6-036 seeded faults; labels from construction.",
  [("Fault sizes?", "Two sizes per class (2 bars and 8 bars), frozen in the fault list."),
   ("Mention rule?", "Metric family and locator overlap; text-only mentions without a locator do not count."),
   ("Why include a guard-fact arm?", "The critic measures deviation from the song's own median; guard facts check "
    "brief bands, so the arms separate the two detector designs.")],
  "Architecture: a counterfactual harness in mg_core src/orchestration (critique_check_counterfactual.cpp) plants "
  "R6-036 fault classes through the one R6-018 planting library, runs the critic arms on faulted and original "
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

F(163, "E47 critique counterfactual fault recall", "Z", [R + "002", R + "112", R + "161", R + "159", R + "061"],
  "T27",
  "experiment", "offline", ["C04-R3", "C06-R4", "C06-R1"], ["E47"], ["tests/r6/e47/", "docs/round6/results/E-47/"],
  "Run E47: planted-fault pairs on the deterministic critic, guard-fact and mock arms; replay arm not applicable "
  "(stored critiques have no counterfactual pair); optional paid or local LLM critic arm named only as an optional "
  "extension (not part of pass; needs a new owner cap)",
  ["research.r6_e47"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-47/result.md"], "See E47. " + B_CF, "See E47 null rule.",
  "R6-004 songs x R6-036 fault classes x 2 sizes; labels from construction.",
  [("LLM critic arm?", "Mock only for pass; a live arm needs a new owner cap."),
   ("Threshold choice?", "0.15 shipped default is primary; 0.10 and 0.25 are ablations."),
   ("Fault-to-metric map?", "Frozen in tests/r6/e47/ with the entry; never edited after data are seen.")],
  "Architecture: the R6-002 runner reads the frozen entry E47 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out (`studio critique check|counterfactual`) on the "
  "frozen songs and fault classes; the experiment adds only `python -I` scripts and frozen inputs under "
  "tests/r6/e47/ and writes results to docs/round6/results/E-47/ with manifest, attempts and deviations. Qt-free "
  "boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and "
  "import the one stats package, and every product action goes through the shipped Release binaries named in the "
  "manifest. Tests: research.r6_e47 first runs the runner self-check and a dry run on a two-unit subset with the "
  "mock provider (manifest complete, outcome field present), then the full registered run.")

F(164, "E48 unsupported-statement rate and explanation consistency", "Z",
  [R + "002", R + "159", R + "160", R + "162", R + "211", R + "032", R + "061"], "T27", "experiment", "offline",
  ["C04-R3", "C05-R1", "C06-R4"], ["E48"], ["tests/r6/e48/", "docs/round6/results/E-48/"],
  "Run E48: checker validation on the frozen R6-211 statement set (labels from a separate generator), splitter recall "
  "on real stored text, the descriptive unsupported/contradicted statement rate on the stored-critique subset (R6-160) "
  "and on mock commentary, plus the cross-seed flip-without-local-change rate of the critic",
  ["research.r6_e48"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-48/result.md"], "See E48. " + B_FAITH, "See E48 null rule.",
  "R6-211 validation set; R6-160 stored-critique subset of the R6-108 corpus; R6-032 mock scripts; R6-004 songs at "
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
  "frozen inputs under tests/r6/e48/ and writes results to docs/round6/results/E-48/ with manifest, attempts and "
  "deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into "
  "sys.path explicitly and import the one stats package, and every product action goes through the shipped Release "
  "binaries named in the manifest. Tests: research.r6_e48 first runs the runner self-check and a dry run on a "
  "two-unit subset with the mock provider (manifest complete, outcome field present), then the full registered "
  "run.")

# ---------------------------------------------------------------- experiments
X(45, "Cost and token model calibration against the Round 5 spend ledger",
  "Does a call-class cost model fitted on recorded Round 5 calls predict held-out per-call USD and output tokens better "
  "than the naive and worst-case rules, with calibrated intervals?",
  ["C11-R3", "C12-R1", "C12-R2"], [R + "156"],
  "Observational, 0 USD. Model (R6-153) vs baselines: B1 shipped worst-case reservation rule (pessimistic input bound "
  "plus max_tokens), B2 naive per-call mean of the training fold, B3 max_tokens-based rule with the calibrated input "
  "factor. Primary split: leave-one-target-out (each campaign target held out); secondary: time-ordered 50/50 split by "
  "dispatch UTC; out-of-sample check on MG-642 wire-claude.jsonl calls not in the ledger (deduplicated by request id). "
  "All records are read through the shared R6-108 census loader (scripts/r6/census/loader.py), the same loader E13 "
  "uses; a record the census does not list is not used.",
  "All paired dispatch/result lines of " + LEDGER + " (about 1,470 calls in tens of targets; exact counts frozen at "
  "registration) plus MG-642 calls. Precision: cluster bootstrap by target; the MDE for the paired APE difference is "
  "computed from the bootstrap SD and reported.",
  "Per-call MAPE of predicted vs charged USD on held-out targets, model minus B2 paired difference.",
  "MAE in USD; per-target run total absolute percentage error; output-token MAPE; 80% and 95% interval coverage; "
  "Brier score of predicted cap-hit (stop at max_tokens) probability; wall_ms MAPE from the latency model; comparisons "
  "with B1 and B3.",
  "Paired differences of absolute percentage error, percentile cluster bootstrap 95% CI (10,000 resamples by target, "
  "seed 20261203); Holm across the three baseline comparisons; MAPE reported with MAE and coverage because MAPE is "
  "asymmetric (Hyndman & Koehler 2006). Coverage with Wilson intervals.",
  "Fixed data set; no interim looks.", "offline",
  "Model MAPE not lower than B2 (Holm-adjusted CI of the difference includes 0 or favours B2), or 80% interval coverage "
  "outside 0.70..0.90.",
  "C11/C12 may say per-call spend is forecastable from recorded history with the stated error and coverage for the "
  "pinned model and campaigns, and caps can be set from measured distributions.",
  "The paper says forecasting was not distinguished from a per-call mean at this n; caps stay fixed defaults.",
  "The model is worse than the naive rule: reported; the forecast is not offered as guidance and the model is revised.")

X(46, "Performance scaling census of engines, analysis and the song pipeline",
  "How do wall time and peak memory of the offline engines, analysis, critic, export and full song pipeline scale with "
  "bars and tracks on one pinned build and host (manuscript limitation 13)?",
  ["C20-R4"], [R + "157"],
  "Census over " + BENCH_GRID + " per stage and for the full pipeline; 2 warm-ups, 10 iterations x 3 process "
  "invocations per cell (Kalibera & Jones 2013); baseline: same-host repeat of the whole census (noise floor); "
  "ablation: analysis restricted to the 39 default metrics vs `--all`.",
  "35 grid cells x 7 stages x 30 timed iterations; 24 R6-004 songs as realism points. Precision: bootstrap CI "
  "half-width of each slope reported; cells whose invocation medians differ by more than 20% are flagged.",
  "Log-log slope of full-pipeline median wall time against note count, with bootstrap 95% CI.",
  "Per-stage slopes; peak working set slope; time and memory at 160 bars x 8 tracks; stage share of total time; "
  "repeat-census agreement (ratio of medians CI).",
  "OLS on log medians per cell; percentile bootstrap (10,000, seed 20261203) resampling iterations within cells and "
  "invocations; one-sided test slope > 1.2 per stage with Holm across stages (Georges et al. 2007 for CI reporting).",
  "Stop after the full census; a host load above 0.5 aborts and is logged.", "offline",
  "Lower bound of the full-pipeline slope CI above 1.2 (superlinear), or any stage whose slope CI lies above 1.2.",
  "The paper replaces 'no systems measurements' with the measured scaling for the stated host and build; C20 cites "
  "the census as re-executable from its manifest.",
  "Slopes are reported with intervals straddling 1.2; the paper says scaling was not distinguished from linear.",
  "A stage is superlinear: named in the paper with its range; a bug is filed and the CI budget pins it.")

X(47, "Critique counterfactual fault recall",
  "Does the independent critic mention a planted musical fault at its location and stop mentioning it after the fix?",
  ["C04-R3", "C06-R4", "C06-R1"], [R + "163"],
  "Planted-fault pairs (faulted vs original) with labels from construction. Arms: independent critic at the shipped "
  "threshold 0.15 (primary), thresholds 0.10/0.25 (ablation), guard-fact detector (brief bands), mock commentary "
  "carrying the findings (plumbing check). Baseline: random-locator critic (findings shuffled over bars, 1,000 "
  "permutations). No replay stratum: the E33 census and the R6-108 corpus hold no counterfactual pairs for stored "
  "critiques.",
  "24 R6-004 songs x 6 fault classes x 2 sizes = 288 pairs; Wilson half-width about 0.14 per class at rate 0.5 "
  "(n=48), about 0.06 overall.",
  "Fault recall: share of faulted songs whose critique mentions the expected metric family at the planted locator, "
  "per fault class at threshold 0.15.",
  "Post-fix persistence rate; recall by fault size; recall vs random-locator baseline; guard-fact arm recall; "
  "threshold ablation; mock commentary carry-through rate.",
  "Wilson 95% intervals per class; exact binomial test of recall > baseline per class with Holm across the 6 classes; "
  "persistence with Wilson intervals.",
  "Fixed set; no interim looks.", "offline",
  "Recall below 0.5 for a fault class whose metric is in the default critic set, or post-fix persistence upper Wilson "
  "bound above 0.2.",
  "C04/C06 may cite measured critic recall and persistence per fault class with intervals.",
  "Rates reported with wide intervals; the paper says the critic's sensitivity is unmeasured beyond these classes.",
  "The critic misses planted faults or keeps flagging fixed ones: C04-R3/C06-R4 are narrowed and the typicality "
  "design is named as the cause where the guard-fact arm succeeds.")

X(48, "Critique checker validity, stored-critique support and explanation consistency",
  "Does the critique checker recover the construction labels of statements written by a separate frozen generator, "
  "what share of stored and mock critique statements is unsupported or contradicted by the facts they cite "
  "(described with its n), and do critic findings flip when their local facts do not change?",
  ["C04-R3", "C05-R1", "C06-R4"], [R + "164"],
  "Stage 1 checker validation: the frozen R6-211 statement set, written by a separate template generator committed "
  "before any checker code (labels from construction, not from the checker author), plus the R6-158 splitter recall "
  "on real stored text with fact-derived references. Stage 2 (descriptive): the stored-critique subset of the R6-108 "
  "corpus (R6-160) against the facts it was given; faithful and planted mock commentary; deterministic critic text "
  "(sanity, expected 100% supported). Secondary: critic findings over 5 seeds per R6-004 song for the "
  "flip-without-local-change rate; repeat identity.",
  "Validation: 600 labelled statements (200 supported, 200 contradicted or unsupported, 200 not checkable). Real-text "
  "splitter recall: every stored critique statement with a fact reference (n frozen at registration). Stored "
  "critiques: all items of the R6-160 subset (a few MG-642 S5a/S5b findings expected; n frozen at registration and "
  "reported). Consistency: 24 songs x 10 seed pairs, unit = song.",
  "Checker recall of contradicted-or-unsupported statements on the R6-211 set, with Wilson 95% interval (validated "
  "jointly with the false-flag rate on supported statements).",
  "False-flag rate on supported statements (Wilson); splitter recall on real stored text with its n; stored-critique "
  "unsupported-or-contradicted rate with its n and interval (descriptive); per-arm rates; not-checkable share; "
  "flip-without-local-change rate; repeat identity count.",
  "Wilson intervals for the validation rates; stage 2 is described only if stage 1 passes (recall >= 0.9 and "
  "false-flag upper Wilson bound <= 0.05); stored-critique and mock rates with Wilson intervals and cluster bootstrap "
  "by critique item (10,000, seed 20261203), not tested against each other or against a threshold. Limits stated: "
  "template statements are cleaner than free prose, and the stored set is too small for an inferential rate.",
  "Fixed sets; the stored-critique count is frozen at registration.", "offline",
  "Checker validation fails: recall below 0.9 or false-flag upper Wilson bound above 0.05 on the R6-211 set.",
  "C04/C05/C06 may cite a checker validated on independently generated statements, its real-text splitting recall, "
  "the described share of stored critique statements backed by facts (with n) and the stability of findings.",
  "The paper reports the checker's validation and says the support of stored LLM critique text is described on a "
  "small n, not established.",
  "The checker fails validation, or stored critiques are mostly unsupported or findings flip without fact changes: "
  "C04-R3/C06-R4 narrowed; the commentary guard is proposed as default.")
