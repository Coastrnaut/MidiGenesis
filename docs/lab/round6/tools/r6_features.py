"""Round 6 feature table (research proposal, RP-160/RP-161).

Single source for docs/lab/round6/ledger-proposal.json and docs/lab/round6/prompts.md.
Placeholder IDs R6-NNN; engineering assigns MG IDs when the owner starts Round 6.
Reason ids (C##-R#) refer to rows of docs/lab/round6/inventory.md.
"""

PH = {
    "A": "Round 6 bootstrap and experiment harness",
    "B": "Round 6 research instruments",
    "C": "Round 6 plan fields and seams",
    "D": "Round 6 detector and validator calibration",
    "E": "Round 6 reproducibility and persistence",
    "F": "Round 6 export and edit contracts",
    "G": "Round 6 provider arms (mock and replay)",
    "H": "Round 6 telemetry and privacy",
    "I": "Round 6 metric and selection honesty",
    "J": "Round 6 plan ablation and album",
    "K": "Round 6 integration",
}

THEMES = {
    "T1": "Experiment harness and evidence flow",
    "T2": "Research instruments in CLI and MCP",
    "T3": "Plan ablation suite (offline)",
    "T4": "Realiser and agent comparisons (mock and replay arms)",
    "T5": "Detector and validator calibration",
    "T6": "Reproducibility",
    "T7": "Plan-field realisation and seams",
    "T8": "Export fidelity",
    "T9": "Telemetry and budget",
    "T10": "Privacy measurement",
    "T11": "Edit-contract measurement",
    "T12": "Selection and metric honesty",
    "T13": "Album structure",
    "T14": "Persistence measurement",
}

FEATURES = []


def F(i, name, ph, preds, theme, kind, cost, reasons, exps, files, scope, tests, accept, evidence,
      hyp, null, fixtures, clarify, plan, blocker=None):
    FEATURES.append(dict(
        n=i, name=name, phase=PH[ph], preds=preds, theme=theme, kind=kind, cost=cost, reasons=reasons,
        experiments=exps, files=files, scope=scope, tests=tests, accept=accept, evidence=evidence, hyp=hyp,
        null=null, fixtures=fixtures, clarify=clarify, plan=plan, blocker=blocker))


R = "R6-"
FIX = "frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest)"

# ---------------------------------------------------------------- A bootstrap and harness
F(1, "Round 6 tooling bootstrap", "A", ["MG-643"], "T1", "research-only", "offline", [], [],
  ["autocreator.md", "docs/round6/", "scripts/ledger.py", "scripts/final_reconcile.py"],
  "Archive the Round 5 plan, make the Round 6 plan active, extend the ledger with the Round 6 records (`ledger.py extend --round 6`) from docs/lab/round6/ledger-proposal.json with MG IDs assigned and proposal-only keys stripped or kept as notes, Spec Kit binding, evidence index, owner review, handoff and final reconciliation scope",
  ["governance.", "docs."],
  "All prior records unchanged; the Round 6 records are pending with predecessors mapped to MG IDs; every governance and docs check green",
  ["docs/round6/round6-plan.md", "docs/round6/ledger-append.json", ".autonomy/evidence/<MG>/owner-review.md"],
  "Behaviour: the ledger accepts the Round 6 records without changing any historical record.",
  "Any historical record changes, or any Round 6 record fails `ledger.py validate`.",
  "docs/lab/round6/ledger-proposal.json, docs/lab/round6/prompts.md, docs/lab/round6/experiments-r6.md",
  [("Keep the proposal-only keys?", "Move them into `notes` as one line each; keep `speckit_prompts` as a note so agents find their prompts."),
   ("Copy experiments-r6.md?", "Yes, to docs/round6/experiments-r6.md unchanged; its sha256 is the preregistration freeze reference.")],
  "Governance-only: Python under scripts/ with `python -I`, no C++ or CMake; follow the Round 5 bootstrap (MG-612) pattern.")

F(2, "Preregistered experiment runner", "A", [R + "001"], "T1", "build", "offline", ["C20-R3"], [],
  ["scripts/r6/", "tests/r6/runner/"],
  "One runner for every Round 6 experiment: reads the frozen entry E-NN from docs/round6/experiments-r6.md, refuses to start when the entry's sha256 differs from the registered hash, writes a run manifest (entry hash, binary sha256, compiler full version and flags, seeds, fixture-set hash, start and end UTC), an attempt log with every exclusion and exit code, a deviation log, and a result file with the primary metric, interval, minimum detectable effect and an explicit `outcome: support|null|contrary|not_estimable|not_run`; `not_estimable` (the data the primary needs do not exist, for example no stored responses for an arm) and `not_run` (a gate such as the E33 replay census was not met) carry a reason and are never rendered as null or as 'not distinguished'",
  ["governance.r6_runner", "governance.r6_runner_refuses_changed_hash", "governance.r6_runner_null_report",
   "governance.r6_stats_parity", "core.r6_stats_parity_reference"],
  "Runner refuses a changed entry hash; manifests carry all listed fields; a planted null fixture produces outcome=null with the MDE stated; a planted no-data fixture produces outcome=not_estimable with its reason and never the null wording; the Python statistics equal the paired_stats.h values on the shared parity fixtures; tests named here pass",
  ["scripts/r6/run_experiment.py", "tests/r6/runner/fixtures/", ".autonomy/evidence/<MG>/runner-selftest.json"],
  "Behaviour: every Round 6 run is reproducible from its manifest and cannot silently change its analysis after data are seen.",
  "The runner accepts a modified entry, or a result file lacks outcome, interval or MDE.",
  "Synthetic entries and outcomes in tests/r6/runner/fixtures/ (no music needed).",
  [("Python or C++?", "Python with `python -I`, invoking the shipped binaries; it adds no dependency beyond the standard library."),
   ("Where do results go?", "docs/round6/results/E-NN/ (result.md, manifest.json, attempts.jsonl, deviations.md) plus .autonomy/evidence/<MG>/."),
   ("Which statistics implementation is the reference?", "The shipped C++ include/midigenesis/analysis/paired_stats.h is the reference for semantics: Wilcoxon signed-rank drops zero differences, uses mid-ranks and the exact conditional null distribution of the doubled ranks up to kExactLimit (300) non-zero pairs and the tie- and continuity-corrected normal approximation above; Holm is step-down with not-run cells counted as p = 1 and ties ordered by input position; percentile intervals use quantile7 (Hyndman-Fan type 7); the rank-biserial bootstrap counts resamples without a non-zero difference as r = 0. The Python code starts from a copy of docs/lab/paper/exp/stats.py (wilson, mcnemar_exact, holm, spearman, kendall_tau_b, bootstrap_ci; copied, never imported from docs/lab) and is aligned to paired_stats.h where they differ (stats.py's bootstrap_ci takes index percentiles, not quantile7); every difference is listed in scripts/r6/stats/README.md."),
   ("Imports under `python -I`?", "`-I` removes the script directory from sys.path, so every entry script inserts its own directory explicitly (`sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))`) before `import stats`, as the existing scripts do; a governance test runs the runner with `python -I` from another working directory.")],
  "Script-only plus ctest registration. Statistics helpers (Wilson, percentile bootstrap 10,000 resamples with seed 20261203 and quantile7 percentiles, Holm, Wilcoxon signed-rank, exact McNemar, Spearman with bootstrap CI) live in the package scripts/r6/stats/ (no scripts/r6/stats.py module, so later features such as R6-121 extend the package instead of converting a module). Parity: a small test executable (tests/r6/runner/stats_parity.cpp, links mg_core only) writes paired_stats.h results for shared fixture vectors to JSON and governance.r6_stats_parity compares the Python results with them; further reference values come from published worked examples, not from values computed by hand.")

F(3, "Build provenance in manifests and per-revision engine version", "A", [R + "001"], "T6", "build", "offline",
  ["C19-R1", "C20-R1"], [],
  ["src/workspace/revision_provenance.cpp", "include/midigenesis/workspace/revision_provenance.h", "src/cli/version_cli.cpp"],
  "Record compiler full version, /fp mode, build type and engine version on every committed workspace revision (not only per workspace) and print them from `midigenesis --version --json`; every reproduce and export manifest carries them",
  ["core.r6_revision_provenance", "cli.r6_version_json"],
  "Each new revision stores compiler, /fp, build type and engine version; old revisions read as `unknown` without migration errors; `--version --json` prints the four fields",
  ["fixture project with revisions from two builds", "cli.r6_version_json output"],
  "Behaviour: a result can name the build that made each revision (C19-R1, C20-R1).",
  "Any revision written after the change lacks a field, or a pre-change project fails to open.",
  "Existing workspace fixtures; a two-build fixture made by rewriting the provenance field in a copy.",
  [("Schema migration?", "Additive column with default `unknown`; schema version bump recorded; old projects open read-write."),
   ("Where does the compiler string come from?", "CMake-generated header with CMAKE_CXX_COMPILER_ID/VERSION and the /fp flag; Qt-free.")],
  "Core change in mg_core (Qt-free); CMake generates the provenance header at configure time.")

F(4, "Frozen brief and fixture sets", "A", [R + "001"], "T1", "research-only", "offline", [], [],
  ["tests/fixtures/r6/"],
  "Create the frozen inputs every experiment uses: 24 prose briefs from the seed family 20261203 (8 genres x 3 stacked-constraint levels, paraphrased, not the X2 template), 24 independent MGL songs written for the project (no copied music, no artist imitation), the planted-transform seed list, and a manifest with sha256 per file and for the set",
  ["governance.r6_fixture_manifest"],
  "Manifest hashes match; every brief states tempo, metre, key, length and section targets as checkable fields alongside its prose; no fixture is derived from a copyrighted song",
  ["tests/fixtures/r6/manifest.json", "tests/fixtures/r6/README.md (provenance per file)"],
  "Behaviour: experiments share one frozen, provenance-recorded input set.",
  "A fixture changes after any registered run without a deviation entry.",
  "Written for the project; provenance note per file.",
  [("Who writes the songs?", "The feature agent, using MGL and offline engines; each file records how it was made."),
   ("Brief targets?", "Each brief has a JSON sidecar with the explicit targets used by the adherence instrument (R6-007).")],
  "Data and docs only; the governance check verifies the manifest with `python -I`.")

# ---------------------------------------------------------------- B instruments
F(5, "Registry-wide metric report engine and seed variance", "B", [R + "001", R + "061"], "T2", "build", "offline",
  ["C03-R3", "C20-R2", "C13-R4"], [],
  ["src/analysis/registry_report.cpp", "include/midigenesis/analysis/registry_report.h", "src/cli/studio_analyze_seeds.cpp"],
  "Own the metric engine behind every registry-wide report: a Qt-free mg_core API that evaluates every registered metric (about 110, not the 39 the legacy `midigenesis analyze` prints) with its family and unknown status, and a seed-variance aggregation that regenerates N seeds for a generator spec and reports per-metric mean, SD and a percentile bootstrap interval. The only new command is `midigenesis_ws studio analyze seeds --spec <generator spec> --n N --json` (R6-061 conventions; file src/cli/studio_analyze_seeds.cpp, collected by the studio_*.cpp glob). `studio analyze --all` is not built here: R6-069 exposes this engine in the studio family (one implementation, no second `analyze --all`); the legacy `midigenesis analyze` stays unchanged",
  ["core.r6_registry_report", "core.r6_seed_variance", "cli.r6_studio_analyze_seeds"],
  "The engine reports every metric in the registry (count equals registry size); `studio analyze seeds --n 5` output is byte-identical across two runs; unknown values are labelled, never zero; no `analyze --all` code path exists outside this engine",
  ["cli.r6_studio_analyze_seeds golden JSON", "core.r6_registry_report count log"],
  "Behaviour: the whole registry and seed variance are reachable through one engine and the studio CLI (C03-R3, C20-R2).",
  "Count differs from the registry, a metric is silently dropped, or a second registry-wide evaluation path exists.",
  "Existing engine fixtures.",
  [("Output format?", "The R6-061 JSON envelope; result schema in docs/round6/contracts/analyze-seeds.md."),
   ("Bootstrap seed?", "20261203, 10,000 resamples, quantile7 percentiles, recorded in the output."),
   ("`midigenesis analyze --all` alias?", "Not added; experiments call only `midigenesis_ws studio ...`, and the legacy command keeps its current output so existing scripts do not change.")],
  "mg_core engine (Qt-free, no I/O) over the existing metric registry (src/analysis/metric_registry.cpp); thin studio handler in mg_studio_cli registered in the R6-061 command table.")

F(6, "Per-metric validity record (MetricCard data)", "B", [R + "001"], "T2", "build", "offline", ["C13-R1"], [],
  ["src/analysis/metric_registry.cpp", "include/midigenesis/analysis/metric_registry.h", "docs/round6/metric-validity.md"],
  "Add one `MetricCard` struct to the metric registry (src/analysis/metric_registry.cpp and its header; not src/analysis/metric_validity.cpp, which is the MG-287 validity harness) and fill it for every registered metric: construct, evidence status (checked / literature-only / unchecked), reference used, known failure modes and `diagnostic, not quality`. This is the only metric metadata layer: R6-138 (relation declarations) and R6-147 (documentation cards) add fields to this struct and fill them; they create no separate table. Surfaces (studio, MCP catalog, GUI tooltip) are R6-199",
  ["core.r6_metric_validity", "governance.r6_metric_validity_table"],
  "100% of registered metrics have a card; cards say `unchecked` where no check exists (no invented status); the generated docs/round6/metric-validity.md equals the registry content",
  ["docs/round6/metric-validity.md generated table"],
  "Behaviour: the product states per metric what has and has not been validated (C13-R1).",
  "Any metric lacks a record or claims checked status without a cited check.",
  "Registry; X6 and paper validity notes for the 5 checked metrics.",
  [("Who fills the records?", "The feature agent, only from status already stated in docs/lab/paper (X6 for the 5 checked metrics) and the registry itself; anything else is `unchecked`. No new literature search."),
   ("Where does the struct live?", "In metric_registry next to MetricSpec; metric_catalog.cpp reads it for export; metric_validity.cpp (mg::validity harness) is not touched."),
   ("Surfaces?", "None here; R6-199 shows the card in the studio CLI, the MCP metrics catalog and the GUI tooltip.")],
  "mg_core data only (Qt-free); a generator script renders the docs table with `python -I`.")

F(7, "Adherence instrument in the studio CLI and MCP", "B", [R + "001", R + "061", R + "177"], "T2", "build", "offline",
  ["C01-R3", "C01-R4", "C04-R2", "C17-R3"], [],
  ["src/cli/studio_adherence.cpp", "src/mcp/evaluation_tools.cpp", "docs/round6/contracts/adherence.md"],
  "Ship `midigenesis_ws studio adherence --brief <json> --plan <mgl> --score <file> --json` (R6-061 conventions; a `midigenesis adherence` alias may forward to the same handler) and MCP `evaluate_adherence`: plan vs brief (tempo, metre, key, length, sections), score vs plan per field, realised-key estimate as a separate non-circular check, chord fit per track; per-field pass/fail plus margin. Both wrap the existing public mg_core API: promptAdherence (include/midigenesis/analysis/analysis.h) and evaluateStructureAdherence (include/midigenesis/analysis/structure_adherence.h); what is missing today is only the CLI and MCP surface. The realised-key check calls the notes-only key mode that R6-177 builds once in mg_core (no second key estimator here); the shipped estimateKey (Krumhansl-Kessler profiles, bass weighted 2.0, a 1.25 boost on the last chord root, so not notes-only) is reported beside it as `shipped`",
  ["cli.r6_studio_adherence", "mcp.r6_evaluate_adherence", "core.r6_adherence_planted"],
  "Planted mismatches (tempo, key, section count, chord) are each reported on the right field; the realised-key check uses the R6-177 notes-only mode, never the declared field and never the chord-root boost; the shipped estimate is shown separately and labelled",
  ["cli.r6_studio_adherence golden reports for planted cases"],
  "Behaviour: a user or agent can ask whether a song meets its plan and brief (C01-R3/R4, C04-R2).",
  "A planted mismatch passes, or the key check reads the declared key or the chord map.",
  "Planted variants of R6-004 songs.",
  [("Tolerances?", "Tempo exact, metre exact, key by the notes-only realised estimate with confidence, length +/- one bar; documented per field in docs/round6/contracts/adherence.md."),
   ("Which key mode is the default?", "Notes-only (R6-177) for the realised-key check from the first release, so no later switch is needed; the shipped estimateKey value is printed beside it. E52 reports agreement of the modes; it does not change this default."),
   ("Does it change promptAdherence or evaluateStructureAdherence?", "No; both are already public mg_core API and stay unchanged; this feature adds wrappers only."),
   ("MCP tool budget?", "Adds one read-only tool; still within the role subsets' 20-tool limit.")],
  "Thin studio handler in mg_studio_cli (src/cli/studio_adherence.cpp, collected by the studio_*.cpp glob) and an MCP tool in src/mcp/evaluation_tools.cpp (mg_mcp links mg_core only); both call the existing public mg_core adherence API and R6-177's key mode; no new core estimator.")

F(8, "Originality screen as a product command", "B", [R + "001", R + "061"], "T2", "build", "offline",
  ["C19-R2", "C19-R3"], [],
  ["src/analysis/originality_screen.cpp", "src/cli/studio_screen.cpp", "src/mcp/inspection_tools.cpp"],
  "Run the near-literal screen (the existing screenOriginality, default threshold 0.35) from `midigenesis_ws studio screen --json` (R6-061 conventions; a `midigenesis screen` alias may forward to the same handler), MCP and GUI export; reports detector name and version, threshold, compared sources with their declared provenance label (stored, not discarded), and states that it is a near-literal screen, not an overlap-risk assessment",
  ["core.r6_screen", "cli.r6_studio_screen", "mcp.r6_screen"],
  "Report always contains detector, version, threshold and source labels; identical input yields a hit, transposed input is reported per the documented rule",
  ["cli.r6_studio_screen golden report"],
  "Behaviour: the screen is reachable and self-describing (C19-R2, C19-R3).",
  "A report omits threshold or detector, or the source label is lost.",
  "Independent fixtures only.",
  [("Threshold?", "Keep 0.35 as `uncalibrated` until E04 reports; the report says so."),
   ("Wording?", "Fixed text: near-literal screen; not a judgement of overlap risk or merit.")],
  "mg_core screen API with stored provenance label (new file src/analysis/originality_screen.cpp over the existing screenOriginality); thin studio handler in mg_studio_cli (src/cli/studio_screen.cpp), MCP and GUI wrappers.")

F(9, "Plan replay and reproduce for MGL songs", "B", [R + "003", R + "061"], "T6", "build", "offline", ["C20-R4", "C03-R4"], [],
  ["src/cli/studio_reproduce.cpp", "src/mgl/replay.cpp"],
  "`midigenesis_ws studio reproduce --mgl <file> --seed <s> [--expect-sha256 <h>] --json` (R6-061 conventions) covers the MGL path: from a stored plan (including LLM-written plans such as the MG-286 accepted MGL files) re-realise and compare SMF sha256 with the recorded output; the legacy `midigenesis reproduce generation_settings.json` keeps working and may forward MGL input to the same mg_core replay API; `plan.replay` MCP tool (read-only)",
  ["cli.r6_studio_reproduce_mgl", "mcp.r6_plan_replay"],
  "Re-realising stored MGL plans reproduces recorded SMF hashes on the same build; mismatches are listed per track",
  ["cli.r6_studio_reproduce_mgl report"],
  "Behaviour: the deterministic path from a recorded plan is re-executable (C20-R4).",
  "Any stored offline plan fails to reproduce on the build that recorded it.",
  "R6-004 MGL songs and stored plans in workspace fixtures.",
  [("Different build?", "Report build mismatch from R6-003 provenance; compare anyway and label."),
   ("Scope of `recorded`?", "Plan text and output hashes; transcripts stay opt-in and are not needed.")],
  "mg_core replay API (new file src/mgl/replay.cpp, Qt-free) shared by the legacy reproduce command (src/cli/main.cpp) and the studio handler src/cli/studio_reproduce.cpp registered in the R6-061 command table.")

F(10, "Objective-conflict diagnostic, Chebyshev ranking and unknown policy", "B", [R + "001"], "T12", "build", "offline",
  ["C14-R1", "C14-R2", "C14-R4"], [],
  ["src/analysis/ranking.cpp", "include/midigenesis/analysis/ranking.h"],
  "Before Pareto ranking report pairwise objective conflict (Kendall tau over the pool) and front size; add Chebyshev scalarisation and a weight sweep as selectable rankers; one documented policy for unknown values used by every ranker, with the missingness rate reported",
  ["core.r6_objective_conflict", "core.r6_chebyshev", "core.r6_unknown_policy"],
  "Known pools give expected tau and fronts; all rankers use one unknown policy; missingness rate printed",
  ["core test vectors"],
  "Behaviour: selection states whether its objectives conflict and how unknowns were handled (C14).",
  "Two rankers disagree on unknown handling, or the diagnostic is absent from the report.",
  "Synthetic pools with known structure.",
  [("Which unknown policy?", "Exclude from the objective and count, never impute zero; ranking reports n per objective."),
   ("Default ranker?", "Unchanged until E11 reports.")],
  "mg_core only.")

F(11, "Lab command surface for library-only capabilities", "B", [R + "001", R + "061"], "T2", "build", "offline",
  ["C14-R3"], [],
  ["src/cli/studio_lab.cpp", "src/evolution/lab.cpp"],
  "`midigenesis_ws studio lab <capability> --json` subcommands (R6-061 conventions; a `midigenesis lab` alias may forward to the same handler) for capabilities reachable only from tests: critic ablation, critique loop (including the MG-281 A1 refinement used by the MG-286 A4 arm), QD search, retry runner; each prints a manifest; documented as research commands",
  ["cli.r6_studio_lab_commands"],
  "Each listed capability runs from the CLI with fixed seeds and produces identical output twice",
  ["cli.r6_studio_lab_commands transcript"],
  "Behaviour: library-only capabilities become reachable for experiments (G2).",
  "A capability still needs a test binary to run.",
  "R6-004 fixtures.",
  [("Stable interface?", "Marked experimental in help text; not part of the user guide."),
   ("Provider calls?", "None; offline only.")],
  "Thin studio handler in mg_studio_cli (src/cli/studio_lab.cpp) over existing mg_core functions (src/evolution/lab.cpp).")

# ---------------------------------------------------------------- C plan fields and seams
F(12, "Recurrence ceilings and guards on campaigns", "C", [R + "001"], "T7", "build", "offline",
  ["C17-R2", "C13-R3"], [],
  ["src/evolution/campaign.cpp", "src/evolution/staged_campaign.cpp", "src/evolution/melody_guards.cpp"],
  "Implement the recurrence upper bound the plan promises (alarm when exact recurrence exceeds the plan ceiling) and apply the MCP evolution guards to campaign and staged campaign",
  ["core.r6_recurrence_ceiling", "core.r6_campaign_guards"],
  "A campaign that raises exact recurrence past the ceiling is flagged and not selected; guards run on all evolution paths",
  ["core test logs"],
  "Behaviour: search cannot exceed declared recurrence silently (C17-R2, C13-R3).",
  "A guarded campaign selects a candidate over the ceiling.",
  "Seeded campaigns on R6-004 songs.",
  [("Default ceiling?", "From the plan's THEME declaration; none declared means no ceiling and a note."),
   ("Guard failure action?", "Reject and record; no silent repair.")],
  "mg_core evolution.")

F(13, "TENSION and CADENCE realisation", "C", [R + "001"], "T7", "build", "offline", ["C17-R4", "C02-R3"], [],
  ["src/mgl/compiler.cpp", "src/generators/narrative_energy.cpp", "src/generators/phrase_architecture.cpp"],
  "Realise the TENSION curve (density, register, dynamics) and CADENCE targets at phrase and section ends, or flag the field as declared-not-realised; engines receive position-in-form cues",
  ["core.r6_tension_realised", "core.r6_cadence_realised"],
  "Realised tension curve correlates with the declared curve above the frozen threshold on fixtures; cadence targets are met at declared ends; unrealised fields are flagged",
  ["core test report"],
  "Behaviour: declared fields are realised or reported as not realised (C17-R4, C02-R3).",
  "A declared field is silently ignored.",
  "R6-004 MGL songs with TENSION/CADENCE.",
  [("Threshold?", "Spearman rho >= 0.7 per song on fixtures, fixed before implementation."),
   ("Byte identity of old songs?", "Songs without these fields keep their hashes; fixture hash changes are versioned explicitly.")],
  "mg_core compiler and generators; historical fixture hashes preserved or versioned.")

F(14, "Seam metrics (frozen before any boundary-aware engine)", "C", [R + "001", R + "006", R + "177"], "T7", "build", "offline",
  ["C02-R3", "C17-R3"], [],
  ["src/analysis/metric_form.cpp", "docs/round6/contracts/seam-metrics.md"],
  "Add seam metrics to the registry and freeze their definitions before any engine change: pitch jump and density step across each section boundary, harmonic continuity across the boundary, and cadence-at-boundary computed on realised notes by R6-177's cadence classifier (classifyCadence, bass and soprano at the phrase end), not by any engine-side rule. Definitions follow the boundary conventions already cited for C02-R3 (closing tonic and long notes at real boundaries) and are frozen in docs/round6/contracts/seam-metrics.md; this feature changes no engine. The boundary-aware engines are R6-200 (melody) and R6-201 (transitions), which may not call these metric functions",
  ["core.r6_seam_metrics", "governance.r6_seam_contract_frozen"],
  "Seam metrics computed for all boundaries of the R6-004 songs; the contract file hash is recorded before R6-200 or R6-201 start; no generator source changes in this feature",
  ["core test report", "docs/round6/contracts/seam-metrics.md sha256"],
  "Behaviour: seams become measurable with definitions fixed before any engine is tuned (C02-R3, C17-R3).",
  "Seam metrics missing on any boundary, or a definition changes after an engine feature started without a deviation entry.",
  "R6-004 songs.",
  [("Why a separate feature?", "E17 measures engines against these metrics, so the metrics must be frozen first and come from the classifier, not from the engine that is built to move them."),
   ("Metric validity?", "Recorded as `unchecked` in the R6-006 MetricCard.")],
  "mg_core analysis only (Qt-free); calls the R6-177 cadence classifier through its header.")

F(15, "Parameter integrity: density, energy and integer checks", "C", [R + "001"], "T7", "build", "offline",
  ["C03-R2", "C16-R1", "C16-R3"], [],
  ["src/generators/groove_algorithms.cpp", "src/generators/percussion_composition.cpp", "src/cli/param_parse.cpp"],
  "Reject or round-and-warn fractional values where only integers act (no silent truncation); remove the 0-0.5 drum energy dead zone or document it as a step; expose a velocity parameter; parameter changes that have no effect are reported",
  ["core.r6_energy_response", "cli.r6_param_integrity"],
  "Fractional input yields a warning or error, never silent truncation; energy 0.1 and 0.4 differ; tests pass",
  ["cli.r6_param_integrity transcript"],
  "Behaviour: every declared parameter value acts or is reported (C03-R2, C16).",
  "Any parameter value is silently ignored.",
  "Parameter grid on one fixture song.",
  [("Error or warning?", "Warning plus rounding, recorded in the manifest; `--strict` makes it an error."),
   ("Hash changes?", "Versioned fixture hash changes for the energy fix.")],
  "mg_core generators plus CLI parsing.")

F(16, "Development detector", "C", [R + "001", R + "018"], "T7", "build", "offline", ["C02-R2", "C15-R2"], [],
  ["src/analysis/metric_development.cpp"],
  "Detect developed (varied, transposed, re-rhythmed) motif occurrences, not only exact recurrence; report occurrence type",
  ["core.r6_development_detector"],
  "Planted developments in fixtures are found by type; error rates are left to E04",
  ["core test report"],
  "Behaviour: development becomes detectable (C02-R2).",
  "Planted developments are not found at all.",
  "Planted variants from R6-018 transform suite.",
  [("Thresholds?", "Fixed in code with a documented default; calibrated by E04."),
   ("Voices?", "Top voice now; all voices via R6-019.")],
  "mg_core analysis.")

F(17, "Brief-constraint re-check gate", "C", [R + "007"], "T4", "build", "offline", ["C06-R2", "C06-R4", "C12-R4", "C01-R3"], [],
  ["src/orchestration/critique_iteration.cpp", "src/orchestration/llm_song_plan.cpp"],
  "Before committing a revision re-check every previously satisfied brief constraint (tempo, key, length, sections) with the adherence instrument; when an accepted plan's tempo or metre differs from the brief, record a visible conflict instead of replacing silently. The decision is an explicit, scriptable approval: the API field `acceptPlanValue` (CLI flag `--accept-plan-value <field>` on the studio song commands) accepts the plan value; without it the brief value is kept and the conflict is reported. The decision and its source are recorded in the revision and the run manifest",
  ["core.r6_recheck_gate", "core.r6_plan_brief_conflict", "core.r6_plan_brief_scripted_approval"],
  "A revision that breaks a satisfied constraint is refused with the field named; a plan-vs-brief tempo conflict is reported; with no approval the brief value is kept; a scripted approver in the tests (flag set) gets the plan value and the decision is recorded; no step waits for a person",
  ["core test logs"],
  "Behaviour: revisions cannot silently undo satisfied constraints (C06-R2) and plan drift is visible (C01-R3).",
  "A breaking revision commits, or a plan tempo overrides the brief silently.",
  "R6-004 briefs with planted conflicts; mock provider replies.",
  [("Override?", "Only through the explicit `acceptPlanValue` field or `--accept-plan-value` flag, recorded in the revision and manifest; the documented default for experiments is no flag (brief value kept, conflict reported)."),
   ("Interactive prompt?", "None in this feature; the GUI may offer the same choice later through the same field, and tests use a scripted approver."),
   ("Provider calls?", "None in tests; mock replies.")],
  "Orchestration layer (Qt-free); no new provider behaviour.")

# ---------------------------------------------------------------- D calibration
F(18, "Planted-transform suite", "D", [R + "004"], "T5", "build", "offline", [], [],
  ["src/analysis/transform_suite.cpp", "tests/r6/transforms/"],
  "Deterministic transforms with ground-truth labels: transpose, re-rhythm, ornament, inner-voice placement, reharmonise, fragment, augment; each output records what was planted where",
  ["core.r6_transform_suite"],
  "Each transform is deterministic per seed and its label file lists every planted occurrence",
  ["tests/r6/transforms/labels/*.json"],
  "Behaviour: detectors can be scored against independent labels (G3).",
  "Labels disagree with the transformed notes.",
  "R6-004 songs.",
  [("Labels independent?", "Yes, from construction, never from the detector under test."),
   ("Transform sizes?", "Documented parameter grid frozen in E04.")],
  "mg_core library plus tool.")

F(19, "All-voices fingerprints and inner-voice motif search", "D", [R + "016"], "T5", "build", "offline",
  ["C18-R2", "C14-R3"], [],
  ["src/analysis/diversity.cpp", "src/analysis/motif_search.cpp"],
  "Fingerprint and motif search over all voices, not only the top note; near-duplicate similarity uses the same fingerprints",
  ["core.r6_all_voices_fingerprint", "core.r6_inner_voice_motif"],
  "Inner-voice planted motifs are found; top-voice results unchanged",
  ["core test report"],
  "Behaviour: detection covers inner voices (C18-R2).",
  "Inner-voice plants never found.",
  "R6-018 outputs.",
  [("Performance budget?", "<= 2x current analysis time on fixtures; measured."), ("Default?", "All voices on; top-only selectable.")],
  "mg_core.")

F(20, "E04 detector calibration run", "D", [R + "002", R + "018", R + "019", R + "008", R + "061"], "T5", "experiment", "offline",
  ["C15-R2", "C18-R2", "C19-R2", "C14-R3"], ["E04"],
  ["tests/r6/e04/", "docs/round6/results/E-04/"],
  "Run E04 through the studio CLI (R6-061): score the within-song detectors (all-voices motif finder R6-019, development detector R6-016, originality screen R6-008) against planted labels on the split frozen for E32 (12 calibration and 12 test songs by the same seed list); negatives are independent R6-004 songs, engine-generated songs from other generator families and the MG-286 stored MGL files. The cross-track near-duplicate guard and its comparison detectors are calibrated only in E32, never here",
  ["research.r6_e04"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/round6/results/E-04/result.md", "manifest.json", "attempts.jsonl"],
  "See E04.", "See E04 null rule.", "R6-018 labelled set.",
  [("Threshold tuning?", "Not on the test split; one calibration/test split by song is shared with E32 and frozen before either entry runs."),
   ("Scope against E32?", "Disjoint: E04 owns within-song recurrence and screen detectors; E32 owns the album near-duplicate guard; a detector is calibrated in one entry only.")],
  "Experiment via the R6-002 runner.")

F(21, "E05 validator error-rate study", "D", [R + "002", R + "004", R + "061"], "T5", "experiment", "offline",
  ["C05-R2", "C05-R3", "C01-R2"], ["E05"],
  ["tests/r6/e05/", "docs/round6/results/E-05/"],
  "Run E05: seeded valid and invalid MGL patches with labels from construction; measure false-pass and false-reject of parse, semantic and lint checks and patch-path visibility",
  ["research.r6_e05"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/round6/results/E-05/result.md", "manifest.json"],
  "See E05.", "See E05 null rule.", "Generated labelled patch set (frozen).",
  [("Label source?", "Construction only (seeded edits of known-valid songs).")],
  "Experiment via the R6-002 runner.")

# ---------------------------------------------------------------- E reproducibility and persistence
F(22, "E01 local determinism census and /fp ablation", "E", [R + "002", R + "003", R + "009", R + "061"], "T6", "experiment", "offline",
  ["C20-R1", "C03-R4", "C20-R3"], ["E01"],
  ["tests/r6/e01/", "docs/round6/results/E-01/"],
  "Run E01 through the studio CLI (R6-061) on the local machine only: same-build repeat of the installed toolchain's Release build, a second build configuration of the same toolchain (the Qt-free core-only Release tree), and a /fp:fast probe build as ablation; realise the frozen census and compare SMF sha256. A second toolchain or machine arm (for example a CI run or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision)",
  ["research.r6_e01"], "Registered analysis ran; result recorded with manifest; per-build hash tables attached",
  ["docs/round6/results/E-01/result.md", "hash tables per build configuration"],
  "See E01.", "See E01 null rule.", "Engine fixtures plus R6-004 MGL songs.",
  [("Second toolchain or machine?", "Not part of the pass. Pass = local census (same-build repeat and core-only build) plus the /fp ablation. A second toolchain or machine is an optional extension (not part of pass; needs a separate owner decision)."),
   ("Workflow change?", "None; no GitHub Actions job, no artefact download, no `gh` call."),
   ("Label?", "Results are labelled per build configuration and toolchain version; nothing is called cross-machine.")],
  "Experiment via the R6-002 runner; builds in the agent's warm slot (Release, core-only Release, and one extra /fp:fast tree) at below-normal priority.")

F(23, "Archive data-only renders and cross-version fixture", "E", [R + "003"], "T6", "build", "offline", ["C09-R4"], [],
  ["src/workspace/archive.cpp", "src/workspace/archive_container.cpp", "tests/fixtures/r6/archive/"],
  "Portable archives include data-only renders (SMF per revision head and a plain JSON note list) so a reader without MidiGenesis gets notes; add a cross-version archive fixture opened by every later build",
  ["core.r6_archive_data_only", "core.r6_archive_cross_version"],
  "Archive contains SMF and note JSON matching the score; the committed fixture opens and reproduces",
  ["core test report"],
  "Behaviour: archives are readable without MidiGenesis (C09-R4).",
  "Notes cannot be read without MidiGenesis code.",
  "R6-004 songs.",
  [("Size cost?", "Measured and reported; renders optional with default on."), ("Transcripts?", "Still excluded by default.")],
  "mg_core workspace.")

F(24, "E16 plan-element perturbation on recorded LLM plans", "E", [R + "002", R + "007", R + "009", R + "061", R + "110"], "T6", "experiment", "offline",
  ["C02-R1", "C17-R1", "C20-R4", "C03-R4"], ["E16"],
  ["tests/r6/e16/", "docs/round6/results/E-16/"],
  "Run E16 through the studio CLI (R6-061): hold the recorded model answers fixed (the MG-286 accepted MGL files under .autonomy/evidence/MG-286/real-claude-20261201T2103Z/mgl/ and real-qwen-ctx66048-20261202T0220Z/mgl/) and apply the plan-element ablations of R6-110's frozen perturbation list (strip THEME, FOLLOW HARMONY, REGISTER or SECTION structure) downstream of the last model turn; re-realise each variant with the recorded cell seed and score it with R6-007. The replay-fidelity question (does a stored session reproduce its recorded outcome) is not asked here: it belongs to E33 alone",
  ["research.r6_e16"], "Registered analysis ran; result recorded with manifest; per-cell paired records attached",
  ["docs/round6/results/E-16/result.md", "manifest.json", "paired-records.jsonl"],
  "See E16.", "See E16 null rule.", "MG-286 stored MGL files and cells.jsonl (mgl_sha256 checked before use); no provider call.",
  [("New provider calls?", "None; the perturbations sit downstream of the last model turn, so every variant completes without a request."),
   ("Overlap with E33?", "None: E33 owns replay fidelity of provider sessions; E16 asks whether plan elements written by an LLM control their target fields."),
   ("Overlap with E02?", "E02 ablates the agent-written R6-004 songs; E16 ablates LLM-written plans; same ablation definitions, disjoint inputs.")],
  "Experiment via the R6-002 runner calling only the studio CLI (studio reproduce, adherence and R6-110's perturbation command).")

F(25, "CLI and MCP promote and merge", "E", [R + "001"], "T14", "build", "offline", ["C09-R3"], [],
  ["src/cli_ws/", "src/mcp/song_workspace_tools.cpp"],
  "Script draft-branch promotion and merge from `midigenesis_ws` and MCP (explicit user action, same checks as the GUI: locks, stale revision refusal, conflict report)",
  ["cli.r6_ws_promote_merge", "mcp.r6_promote_merge"],
  "Promote and merge from CLI give the same revisions as the GUI path on fixtures; stale revisions are refused",
  ["cli transcript"],
  "Behaviour: persistence experiments can be scripted (C09-R3).",
  "CLI result differs from GUI path.",
  "Workspace fixtures.",
  [("Autonomous promotion?", "No; command requires an explicit flag naming the branch, as user promotion.")],
  "Workspace service API; no new mutable store.")

F(26, "E08 kill-and-recover over real histories", "E", [R + "002", R + "025", R + "061"], "T14", "experiment", "offline",
  ["C09-R1", "C09-R2", "C07-R2"], ["E08"],
  ["tests/r6/e08/", "docs/round6/results/E-08/"],
  "Run E08: kill the workspace process at random points during scripted histories and recover",
  ["research.r6_e08"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-08/result.md"],
  "See E08.", "See E08 null rule.", "Scripted histories from R6-004 songs.",
  [("Power cut?", "Not part of the pass; process kill is the registered fault. A power-cut arm is an optional extension (not part of pass; needs a separate owner decision).")],
  "Experiment via runner.")

# ---------------------------------------------------------------- F export and edit contracts
F(27, "Package export fidelity report", "F", [R + "001"], "T8", "build", "offline", ["C08-R3", "C08-R1"], [],
  ["src/export/package.cpp", "src/midi/smf.cpp"],
  "Every export lists what it dropped (tempo changes, key changes, within-chord duration differences, duplicate pitches, same-pitch overlaps) in a sidecar report and the UI; structure check runs on bundles",
  ["core.r6_export_drop_report", "cli.r6_export_report"],
  "Planted drop cases each appear in the report; no export silently drops",
  ["export report goldens"],
  "Behaviour: export differences are enumerable (C08).",
  "A planted drop is missing from the report.",
  "Planted export fixtures.",
  [("Fix drops or report?", "Report all; fix the same-pitch overlap; others listed for later.")],
  "mg_core export.")

F(28, "E07 MIDI roundtrip with two comparison methods", "F", [R + "002", R + "027", R + "061"], "T8", "experiment", "offline",
  ["C08-R2", "C08-R4", "C08-R1"], ["E07"],
  ["tests/r6/e07/", "docs/round6/results/E-07/"],
  "Run E07 through the studio CLI (R6-061): export, re-import, compare notes, tempo and metre maps with two in-house comparison methods. A third-party reader arm is an optional extension (not part of pass; needs a separate owner decision for the download)",
  ["research.r6_e07"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-07/result.md"],
  "See E07.", "See E07 null rule.", "R6-004 songs and engine fixtures.",
  [("Third-party reader?", "Not part of the pass; the two in-house methods are the registered analysis. A third-party reader is an optional extension (not part of pass; no download in Round 6).")],
  "Experiment via runner.")

F(29, "Note-level section locks and declared scope", "F", [R + "001"], "T11", "build", "offline", ["C07-R3", "C07-R4"], [],
  ["src/workspace/service.cpp", "src/workspace/selective_merge.cpp", "include/midigenesis/core/region_locks.h", "src/workspace/scope_check.cpp"],
  "Section locks protect notes on every path (whole-score commits, agent proposals, selective merges); commits declare their scope and are refused when notes outside it change; dropped clashing notes are reported. Lock enforcement lives in src/workspace/service.cpp (commit path) and src/workspace/selective_merge.cpp (merge path), both over the lock types in include/midigenesis/core/region_locks.h; scope checking goes into the new file src/workspace/scope_check.cpp called from both",
  ["core.r6_section_lock_notes", "core.r6_declared_scope"],
  "A whole-score commit changing a locked section's notes is refused; out-of-scope changes refused; tests pass",
  ["core test logs"],
  "Behaviour: lock grain is the same on every path (C07-R3/R4).",
  "Any path changes locked notes.",
  "Workspace fixtures with locks.",
  [("Old projects?", "Lock metadata reinterpreted; no migration of notes."),
   ("Where is the lock check today?", "service.cpp (commit) and selective_merge.cpp (merge), both including region_locks; there is no src/workspace/state.cpp.")],
  "Workspace service (Qt-free core part); one shared scope check called from the commit and merge paths.")

F(30, "Semantic merge check", "F", [R + "029", R + "177"], "T11", "build", "offline", ["C04-R4", "C07-R1"], [],
  ["src/workspace/merge_conflicts.cpp", "src/workspace/selective_merge.cpp"],
  "Extend the existing conflict report of src/workspace/merge_conflicts.cpp (and its use in src/workspace/selective_merge.cpp) so that, beyond spatial overlap, it flags merges that create register collisions, parallel fifths or octaves between merged parts (from R6-177's located checkers, which reuse metric_voice.cpp; no third implementation) or chord-fit drops. Advisory: a flagged merge commits only with the explicit, scriptable approval `acceptSemantic` (CLI flag `--accept-semantic` on `studio branch merge`), recorded in the revision; without it the merge is held and reported",
  ["core.r6_semantic_merge", "core.r6_semantic_merge_scripted_approval"],
  "Planted semantic clashes flagged; clean merges pass; a flagged merge without approval commits nothing; a scripted approver in the tests commits it and the approval is recorded; no step waits for a person",
  ["core test report"],
  "Behaviour: merges report musical clashes (C04-R4).",
  "Planted clash not flagged.",
  "Planted merge fixtures.",
  [("Blocking?", "Advisory, but a flagged merge needs the explicit `acceptSemantic` / `--accept-semantic` approval; experiments state the flag in their manifest (documented default: not set, merge held and counted)."),
   ("Parallel-fifth logic?", "Calls R6-177's located checkers (which reuse metric_voice.cpp); no new voice-leading code here.")],
  "Workspace service (Qt-free) extending merge_conflicts.cpp and selective_merge.cpp, using mg_core checkers.")

F(31, "E06 X4b edit-contract experiment", "F", [R + "002", R + "029", R + "030", R + "061"], "T11", "experiment", "offline",
  ["C07-R1", "C04-R4"], ["E06"],
  ["tests/r6/e06/", "docs/round6/results/E-06/"],
  "Run E06: disjoint and overlapping proposals from several principals; count false refusals and lost accepted changes",
  ["research.r6_e06"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-06/result.md"], "See E06.", "See E06 null rule.", "Scripted proposals on R6-004 songs.",
  [("Principals?", "Scripted CLI and MCP clients; no providers.")], "Experiment via runner.")

# ---------------------------------------------------------------- G provider arms

F(32, "Fault-injection decorator over the scripted mock provider", "G", [R + "001"], "T4", "build", "offline", [], [],
  ["src/ai/fault_injection_provider.cpp", "include/midigenesis/ai/fault_injection_provider.h", "tests/r6/mock_llm/"],
  "A thin decorator over the existing ScriptedModelProvider (include/midigenesis/ai/provider.h; authored scripted replies, isMock() true) that injects refusals, malformed output, truncated streams, timeouts, 429/5xx, uncertain delivery, latency and cost on a declared schedule for experiment dry runs. It replays nothing: authored replies come from ScriptedModelProvider and recorded replies only from the existing ReplayProvider (include/midigenesis/ai/audit.h) and its strict extension; MockProvider (include/midigenesis/ai/ai.h) stays unchanged. The decorated provider never counts as a real model and is labelled `mock` in every manifest",
  ["core.r6_mock_provider"],
  "Dry runs of every provider arm complete at 0 USD with label `mock`; mock results are never reported as model results",
  ["core test logs"],
  "Behaviour: every provider experiment can be dry-run offline.",
  "A mock result is reported without the mock label.",
  "Authored reply scripts.",
  [("Network?", "None; in-process."),
   ("Why not a new mock class?", "ScriptedModelProvider, MockProvider, RecordingProvider and ReplayProvider already exist; only the fault schedule is missing.")],
  "src/ai (Qt-free) decorator plus provider factory registration; no new replay or scripted-reply logic.")

F(33, "E14 mocked provider fault grid", "G", [R + "002", R + "032", R + "061"], "T9", "experiment", "offline",
  ["C12-R3", "C11-R4"], ["E14"],
  ["tests/r6/e14/", "docs/round6/results/E-14/"],
  "Run E14: fault types (timeout, 429, 5xx, malformed, refusal, truncated stream, uncertain delivery) x retry policy on the mock provider",
  ["research.r6_e14"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-14/result.md"], "See E14.", "See E14 null rule.", "Mock fault scripts.",
  [("Real providers?", "No; the grid is mock only.")], "Experiment via runner.")

F(34, "Single-agent arm", "G", [R + "032"], "T4", "build", "offline", ["C04-R1", "C04-R3"], [],
  ["src/orchestration/single_agent_arm.cpp"],
  "One agent with the same partition, tools and budget as the role team, for matched comparisons",
  ["core.r6_single_agent_arm"],
  "Mock dry run produces a complete song with the same budget accounting as the role arm",
  ["core test logs"], "Behaviour: an RQ04 comparison arm exists.", "Arm cannot run at matched budget.",
  "Mock replies.", [("Same tools?", "Union of the role subsets, capped at 20 tools; if the union exceeds 20, the kept list (and the dropped tools) is frozen in docs/round6/contracts/single-agent-tools.json before any run and named in E19, so the drop rule is not an unrecorded confound.")], "Orchestration (Qt-free).")

F(35, "Direct-notes and checked-LLM arms", "G", [R + "032"], "T4", "build", "offline", ["C01-R1", "C03-R1", "C01-R2"], [],
  ["src/orchestration/direct_notes_arm.cpp"],
  "Arm B: the LLM writes notes directly (MGL NOTE patches) from the brief; arm C: B plus the same lint, verifiers and best-of-k at matched calls; refusals and malformed outputs counted per attempt",
  ["core.r6_direct_notes_arm", "core.r6_checked_llm_arm"],
  "Both arms dry-run on the mock provider with matched call budgets; attempt records complete",
  ["core test logs"], "Behaviour: RQ01 arms exist.", "Arms cannot match calls.",
  "Mock replies.", [("k?", "Matched to plan arm call count, recorded in the manifest.")], "Orchestration.")

F(36, "Seeded-fault diagnosis harness", "G", [R + "032", R + "018"], "T4", "build", "offline", ["C05-R1", "C05-R4"], [],
  ["src/orchestration/diagnosis_harness.cpp", "tests/r6/faults/"],
  "Songs with seeded musical faults (labelled), three arms: no tools, precomputed facts, tool calls; scores localisation and classification; classifies tool-trace failures",
  ["core.r6_diagnosis_harness"],
  "Mock dry run scores a known answer key exactly",
  ["core test logs"], "Behaviour: RQ05 can run.", "Scoring disagrees with the key.",
  "Seeded faults from R6-018.", [("Fault classes?", "Frozen list in E20."),
   ("Planting code?", "Fault classes are added to R6-018's seeded planting library with its label schema; no second planting generator.")], "Orchestration plus fixtures.")

F(37, "Repair, resample and self-critique arms", "G", [R + "032", R + "017"], "T4", "build", "offline",
  ["C06-R1", "C06-R3", "C06-R4", "C02-R4"], [],
  ["src/orchestration/revision_arms.cpp"],
  "Three revision strategies at matched budget with a configurable round limit; per-round constraint satisfaction recorded",
  ["core.r6_revision_arms"],
  "Mock dry run records per-round curves for all three arms",
  ["core test logs"], "Behaviour: C06 comparisons can run.", "Arms not budget-matched.",
  "Mock replies.", [("Round limit?", "1..4, recorded.")], "Orchestration.")

GATE = ("The replay arm is gated on the E33 replay census (R6-112): it runs only on cells whose recordings are exact-bound "
        "(strict request hash; R6-107 strict replay, R6-108 builder, R6-109 validity check, R6-111 adapter) and reports the "
        "coverage table (arm x brief: exact-bound, rebuilt, uncovered) first; Round 5 stored no reply bodies for these arms "
        "on R6-004 briefs, so expected coverage is zero and the expected outcome is `not_estimable` with the census as the "
        "reason; an uncovered cell is never filled by mock, by a rebuilt request or by a live call")
GATE_Q = ("Coverage below the gate?", "The registered contrast is not run: outcome `not_estimable: no stored responses for "
          "this arm` with the coverage table; it is never reported as null or 'not distinguished'.")
RPREDS = [R + "002", R + "061", R + "106", R + "107", R + "108", R + "109", R + "111", R + "112"]

F(38, "E18 RQ01 readiness: plan vs direct notes vs checked LLM (mock, replay gated on E33)", "G", RPREDS + [R + "035", R + "007"], "T4", "experiment", "offline",
  ["C01-R1", "C03-R1", "C01-R2", "C01-R3"], ["E18"],
  ["tests/r6/e18/", "docs/round6/results/E-18/"],
  "Run E18 as a pipeline-readiness entry through the studio CLI (R6-061) at 0 USD: the deterministic mock arm (R6-032) runs arms A, B and C end to end as a pipeline check (never reported as a model result). " + GATE + ". The recorded-arm comparison that does exist (MG-286 direct MGL vs MGL with tools vs A4) is E56, not this entry. A paid arm with new calls is an optional extension (not part of pass; needs a new owner cap)",
  ["research.r6_e18_mock", "research.r6_e18_coverage"],
  "Mock arm ran through the studio CLI with zero outbound connections; coverage table recorded with manifest; outcome `not_estimable` with reason unless the E33 gate is met, in which case the registered contrast ran on the gated cells only",
  ["docs/round6/results/E-18/result.md", "manifest.json", "attempts.jsonl", "coverage.json"], "See E18.", "See E18 null rule.",
  "R6-004 briefs; cassettes from R6-108 bound by the E33 census (no new provider call).",
  [("Models?", "Only the model ids recorded with exact-bound cassettes; no new model call; no silent switch."),
   GATE_Q,
   ("Paid arm?", "Optional extension outside the Round 6 pass; not run.")],
  "Experiment via the R6-002 runner calling only the studio CLI; replay through R6-107/R6-111, gated by R6-112's census.")

F(39, "E19 RQ04 readiness: roles vs single agent (mock, replay gated on E33)", "G", RPREDS + [R + "034"], "T4", "experiment", "offline",
  ["C04-R1", "C04-R3"], ["E19"], ["tests/r6/e19/", "docs/round6/results/E-19/"],
  "Run E19 as a pipeline-readiness entry through the studio CLI (R6-061) at 0 USD: the mock arm runs the role team and the single agent (R6-034) end to end as a pipeline check. " + GATE + ". A paid arm is an optional extension (not part of pass; needs a new owner cap)",
  ["research.r6_e19_mock", "research.r6_e19_coverage"],
  "Mock arm ran through the studio CLI offline; coverage table recorded with manifest; outcome `not_estimable` with reason unless the E33 gate is met",
  ["docs/round6/results/E-19/result.md", "coverage.json"], "See E19.", "See E19 null rule.", "R6-004 briefs; cassettes bound by the E33 census.",
  [("Budget matching?", "Token budget per song as recorded with exact-bound cassettes; mismatched pairs excluded and counted."),
   GATE_Q,
   ("Paid arm?", "Optional extension outside the Round 6 pass; not run.")],
  "Experiment via the R6-002 runner calling only the studio CLI; replay through R6-107/R6-111, gated by R6-112's census.")

F(40, "E20 RQ05 readiness: seeded-fault diagnosis (mock, replay gated on E33)", "G", RPREDS + [R + "036"], "T4", "experiment", "offline",
  ["C05-R1", "C05-R4"], ["E20"], ["tests/r6/e20/", "docs/round6/results/E-20/"],
  "Run E20 as a pipeline-readiness entry through the studio CLI (R6-061) at 0 USD: the mock arm runs the no-tools, precomputed-facts and tool-call arms on the R6-036 seeded-fault songs and is scored against the answer key as a pipeline check. " + GATE + " (R6-036's fault songs are new, so no stored response can exist for them). A paid arm is an optional extension (not part of pass; needs a new owner cap)",
  ["research.r6_e20_mock", "research.r6_e20_coverage"],
  "Mock arm ran through the studio CLI offline and scored the known answer key exactly; coverage table recorded with manifest; outcome `not_estimable` with reason unless the E33 gate is met",
  ["docs/round6/results/E-20/result.md", "coverage.json"], "See E20.", "See E20 null rule.", "R6-036 fault set; cassettes bound by the E33 census.",
  [("Tools?", "Read and analyze tools only, <= 20, propose-only; replayed tool calls are re-executed against the current tools and differences are counted."),
   GATE_Q,
   ("Paid arm?", "Optional extension outside the Round 6 pass; not run.")],
  "Experiment via the R6-002 runner calling only the studio CLI; replay through R6-107/R6-111, gated by R6-112's census.")

F(41, "E21 readiness: repair vs resample vs self-critique (mock, replay gated on E33)", "G", RPREDS + [R + "037"], "T4", "experiment", "offline",
  ["C06-R1", "C06-R3", "C02-R4"], ["E21"], ["tests/r6/e21/", "docs/round6/results/E-21/"],
  "Run E21 as a pipeline-readiness entry through the studio CLI (R6-061) at 0 USD: the mock arm runs located repair, resample and self-critique (R6-037) with the R6-017 re-check as a pipeline check. " + GATE + ". A paid arm is an optional extension (not part of pass; needs a new owner cap)",
  ["research.r6_e21_mock", "research.r6_e21_coverage"],
  "Mock arm ran through the studio CLI offline; coverage table recorded with manifest; outcome `not_estimable` with reason unless the E33 gate is met",
  ["docs/round6/results/E-21/result.md", "coverage.json"], "See E21.", "See E21 null rule.", "R6-004 briefs with failed constraints; cassettes bound by the E33 census.",
  [("Constraint families?", "Tempo/metre, key, length/sections, chord fit."),
   GATE_Q,
   ("Paid arm?", "Optional extension outside the Round 6 pass; not run.")],
  "Experiment via the R6-002 runner calling only the studio CLI; replay through R6-107/R6-111, gated by R6-112's census.")

F(42, "E22 readiness: local Qwen configuration spread (mock, replay gated on E33)", "G", RPREDS + [R + "043"], "T4", "experiment", "offline",
  ["C11-R1"], ["E22"], ["tests/r6/e22/", "docs/round6/results/E-22/"],
  "Run E22 as a pipeline-readiness entry through the studio CLI (R6-061) at 0 USD with no LM Studio use: the mock arm runs the wording x repeat grid as a pipeline check. " + GATE + "; the spread across wordings needs at least 2 recorded wordings for one configuration and MG-286 recorded one prompt kit, so the wording spread is expected to be not estimable (the recorded seed-to-seed spread of that one configuration is reported descriptively by E56). A live local arm is an optional extension (not part of pass; needs a new owner cap)",
  ["research.r6_e22_mock", "research.r6_e22_coverage"],
  "Mock arm ran through the studio CLI offline; coverage table recorded with manifest; outcome `not_estimable` with reason unless the E33 gate is met",
  ["docs/round6/results/E-22/result.md", "coverage.json"], "See E22.", "See E22 null rule.", "R6-004 briefs; cassettes bound by the E33 census.",
  [("Which model?", "Only the configuration recorded with exact-bound cassettes (quantisation and runtime from the audit); no LM Studio run."),
   ("Too few wordings stored?", "Fewer than 2 recorded wordings means `not_estimable`, reported with the count; never 'spread small'."),
   GATE_Q],
  "Experiment via the R6-002 runner calling only the studio CLI; replay through R6-107/R6-111, gated by R6-112's census.")

# ---------------------------------------------------------------- H telemetry and privacy
F(43, "Audit telemetry fields and audit export", "H", [R + "001"], "T9", "build", "offline", ["C11-R3", "C11-R4"], [],
  ["src/ai/audit.cpp", "include/midigenesis/ai/audit.h"],
  "Record per-call latency, stop reason, cache read and write separately, runtime, weight format and quantisation for local models; export the audit as redacted JSON lines with a per-configuration summary table",
  ["core.r6_audit_fields", "cli.r6_audit_export"],
  "New fields present for mock calls; export contains no prompt text or credentials",
  ["export goldens"], "Behaviour: telemetry needed by E13/E22 exists (C11-R3).",
  "Any field missing or export leaks content.", "Mock calls.",
  [("Content in export?", "Never; counts and codes only.")], "src/ai, Qt-free part.")

F(44, "Pin-model option", "H", [R + "001"], "T9", "build", "offline", ["C11-R2"], [],
  ["src/ai/claude_connect.cpp", "src/ai/model_parameters.cpp"],
  "The person can pin an exact model id instead of the newest Opus; experiments always pin; the pinned id and any capability probe result are recorded",
  ["core.r6_pin_model"],
  "Pinned id used for every call; no silent change when a newer model appears",
  ["core test logs"], "Behaviour: runs are tied to a model version (C11-R2).",
  "A pinned run uses another model.", "Mock model list.",
  [("Default?", "Newest Opus stays the default for normal use (owner MG-587).")], "src/ai.")

F(45, "Requested-form completion check, cap-hit counters and retry alignment", "H", [R + "007"], "T9", "build", "offline",
  ["C12-R1", "C12-R2", "C12-R3", "C12-R4"], [],
  ["src/ai/budget.cpp", "src/workspace/retry_policy.cpp"],
  "Count cap hits per call class; check a whole multi-call plan against the role's share up front; after a normally ended plan compare delivered sections, length and tempo with the brief; align retry rules with the documented policy (5xx handling stated in docs)",
  ["core.r6_cap_hits", "core.r6_plan_budget_precheck", "core.r6_requested_form"],
  "Counters increment on mock cap hits; precheck refuses an over-share plan; incomplete form flagged",
  ["core test logs"], "Behaviour: budget behaviour is measurable (C12).", "Any counter or check missing.",
  "Mock replies.", [("Auto-resend?", "Never for uncertain requests; unchanged.")], "src/ai and workspace.")

F(46, "E13 telemetry and stored-attempt mining", "H", [R + "002", R + "043", R + "061"], "T9", "experiment", "offline",
  ["C12-R1", "C12-R3", "C11-R4", "C01-R2"], ["E13"], ["tests/r6/e13/", "docs/round6/results/E-13/"],
  "Run E13 on existing logs and stored attempts (0 USD)", ["research.r6_e13"],
  "Registered analysis ran; result recorded with manifest", ["docs/round6/results/E-13/result.md"],
  "See E13.", "See E13 null rule.", "Existing redacted audit logs and MG-624 drafts.",
  [("Raw transcripts?", "Not used; counts only.")], "Experiment via runner.")

F(47, "Tool-result redaction and loopback-bind check", "H", [R + "001"], "T10", "build", "offline",
  ["C10-R2", "C10-R1", "C10-R3"], [],
  ["src/ai/privacy.cpp", "src/ai/connection_status.cpp"],
  "Apply redaction and the turn cap to tool-result text; warn when a local model server listens on a non-loopback address; audit allowlisted and user-added hosts for relay endpoints",
  ["core.r6_tool_result_redaction", "core.r6_loopback_bind_check"],
  "Planted secrets in tool results are redacted; non-loopback bind raises a warning",
  ["core test logs"], "Behaviour: tool results follow the same privacy path (C10-R2).",
  "A planted secret reaches a payload.", "Planted tool results.",
  [("Block or warn on bind?", "Warn and require consent; no silent connect.")], "src/ai.")

F(48, "E15 canary egress test", "H", [R + "002", R + "047", R + "061"], "T10", "experiment", "offline",
  ["C10-R1", "C10-R3", "C10-R4"], ["E15"], ["tests/r6/e15/", "docs/round6/results/E-15/"],
  "Run E15 through the studio CLI (R6-061): offline runs with canaries through a logging loopback mock. Primary egress check out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` (and UDP endpoints with `Get-NetUDPEndpoint`) for every studio CLI process at a fixed interval and records every non-loopback endpoint; the in-process network counters (MG-292) are a secondary check. Polling can miss very short-lived connections; the interval and this limit are stated in the result. An OS packet capture arm is an optional extension (not part of pass; needs a separate owner decision)",
  ["research.r6_e15"], "Registered analysis ran; result recorded with manifest", ["docs/round6/results/E-15/result.md"],
  "See E15.", "See E15 null rule.", "R6-004 briefs with canary strings.",
  [("Packet capture?", "Not part of the pass; the registered result uses out-of-process endpoint polling plus the loopback mock, with in-process counters as secondary. An OS packet capture (pktmon) is an optional extension (not part of pass)."),
   ("Polling interval?", "100 ms, frozen in E15; the result states that connections shorter than the interval may be missed.")],
  "Experiment via runner.")

# ---------------------------------------------------------------- I metric and selection honesty
F(49, "Human-referenced bands and style-band diagnosis", "I", [R + "006"], "T12", "build", "offline",
  ["C15-R1", "C16-R2", "C16-R4", "C13-R2", "C15-R3"], [],
  ["src/analysis/metric_style.cpp", "src/orchestration/genre_specialist.cpp"],
  "Store human-reference statistics as bands for matching metrics only, from a fixed, pre-listed reference set: the links already verified in docs/lab/paper/lit/C13.json, C15.json and C16.json whose numbers are already quoted there (copied into docs/round6/style-bands-sources.json in the feature's first commit with the link key, quote and page or table); no new literature search, download or reading. A band is created only where the source's measure name maps to a registry metric through a fixed mapping table frozen in the same file; every other source is listed as `literature-only, not transcribed`. Diagnose a song against bands; treat genre ranges as soft everywhere (genre specialist included); label loop-vs-form discrimination as unvalidated",
  ["core.r6_style_bands", "core.r6_genre_soft_ranges", "governance.r6_style_band_sources"],
  "Every band cites a pre-listed source and its measure; a band from a source outside the frozen list or with an unmapped measure is refused; genre specialist no longer treats ranges as hard",
  ["docs/round6/style-bands.md"], "Behaviour: references are explicit and matched (C15-R1, C16-R4).",
  "A band without citation or with a mismatched measure is used.", "Published statistics only; no corpora copied.",
  [("Downloads or new searches?", "None; only numbers already quoted in the verified docs/lab/paper/lit records are used."),
   ("Measure matching?", "By the frozen mapping table only; no judgement call during implementation; unmapped sources stay `literature-only, not transcribed`.")], "mg_core analysis; orchestration change.")

F(50, "E09 seed variance", "I", [R + "002", R + "005", R + "061"], "T12", "experiment", "offline",
  ["C13-R4", "C13-R1"], ["E09"], ["tests/r6/e09/", "docs/round6/results/E-09/"],
  "Run E09", ["research.r6_e09"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-09/result.md"], "See E09.", "See E09 null rule.", "R6-004 briefs.",
  [("Seeds?", "20 per brief from the 20261203 family.")], "Experiment via runner.")

F(51, "E10 composite exploitation probe", "I", [R + "002", R + "012", R + "007", R + "061"], "T12", "experiment", "offline",
  ["C13-R3"], ["E10"], ["tests/r6/e10/", "docs/round6/results/E-10/"],
  "Run E10", ["research.r6_e10"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-10/result.md"], "See E10.", "See E10 null rule.", "R6-004 songs.",
  [("Campaign size?", "Fixed in E10.")], "Experiment via runner.")

F(52, "E11 X7b selection comparison and missingness audit", "I", [R + "002", R + "010", R + "007", R + "061"], "T12", "experiment", "offline",
  ["C14-R1", "C14-R2", "C14-R4"], ["E11"], ["tests/r6/e11/", "docs/round6/results/E-11/"],
  "Run E11", ["research.r6_e11"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-11/result.md"], "See E11.", "See E11 null rule.", "Candidate pools from R6-004 briefs.",
  [("Pool size?", "Fixed in E11.")], "Experiment via runner.")

# ---------------------------------------------------------------- J ablation and album
F(53, "E02 plan ablation suite", "J", [R + "002", R + "007", R + "011", R + "061"], "T3", "experiment", "offline",
  ["C02-R1", "C17-R1", "C15-R4", "C15-R3"], ["E02"], ["tests/r6/e02/", "docs/round6/results/E-02/"],
  "Run E02 through the studio CLI (R6-061): full plan vs flat, THEME stripped, FOLLOW HARMONY stripped, REGISTER off, and the engine-dependency ablation (bass and chord engines no longer follow the plan's harmony and role assignments; the offline path has no LLM role context to remove)",
  ["research.r6_e02"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-02/result.md"], "See E02.", "See E02 null rule.", "R6-004 MGL songs and briefs.",
  [("Ablation by edit?", "Mechanical MGL rewrites, frozen as files before the run.")], "Experiment via runner.")

F(54, "E03 X3b parameter adherence", "J", [R + "002", R + "015", R + "013", R + "061"], "T7", "experiment", "offline",
  ["C03-R2", "C16-R1", "C16-R3", "C17-R4"], ["E03"], ["tests/r6/e03/", "docs/round6/results/E-03/"],
  "Run E03", ["research.r6_e03"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-03/result.md"], "See E03.", "See E03 null rule.", "Parameter grid on R6-004 songs.",
  [("Grid?", "Fixed in E03.")], "Experiment via runner.")

F(55, "E17 seam baseline", "J", [R + "002", R + "014", R + "177", R + "200", R + "201", R + "061"], "T7", "experiment", "offline",
  ["C02-R3", "C17-R3"], ["E17"], ["tests/r6/e17/", "docs/round6/results/E-17/"],
  "Run E17 through the studio CLI (R6-061): current engines vs the boundary-aware engines (R6-200 melody, R6-201 transitions) scored with the seam metrics frozen by R6-014 before either engine feature started; the primary is the held-out cadence-at-boundary rate from R6-177's classifier on realised notes", ["research.r6_e17"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-17/result.md"], "See E17.", "See E17 null rule.", "R6-004 songs.",
  [("Metric validity?", "Seam metrics stay diagnostics.")], "Experiment via runner.")

F(56, "Album checks: palette, signature, arc baseline and order profiles", "J", [R + "019"], "T13", "build", "offline",
  ["C18-R1", "C18-R3", "C18-R4"], [],
  ["src/composer/album.cpp", "src/composer/album_metrics.cpp", "src/workspace/album_store.cpp"],
  "Check the declared album palette and harmonic signature on realised tracks; arc check reports a shuffled-order baseline distribution; order profiles selectable (not one hard-coded arc); cross-track duplication screen with a stated threshold",
  ["core.r6_album_palette", "core.r6_album_arc_shuffle", "core.r6_album_dup_screen"],
  "Palette violations flagged; arc report shows observed vs shuffle percentile; duplication threshold reported",
  ["core test logs"], "Behaviour: album constraints are checked, not only declared (C18).",
  "A declared album constraint is never checked.", "Album fixtures from R6-004 songs.",
  [("Default arc?", "None preselected: the profile is an explicit parameter (`orderProfile` in the API, `--order-profile <name>` on the studio album commands), recorded in the album and the manifest; with no profile the arc check reports `no profile chosen` and runs no arc test. Experiments name the profile in their entry; tests use a scripted choice."),
   ("Duplication screen?", "Queries the all-voices fingerprints of R6-019; no separate fingerprint code.")], "mg_core composer and workspace.")

F(57, "E12 shared bible vs independent songs: preregistered B-vs-C contrast on the E31 runs", "J", [R + "002", R + "056", R + "061", R + "104"], "T13", "experiment", "offline",
  ["C18-R1", "C18-R3"], ["E12"], ["tests/r6/e12/", "docs/round6/results/E-12/"],
  "Run E12 through the studio CLI (R6-061) on the frozen outputs of E31 (R6-104): the preregistered contrast arm B (shared bible, independently realised songs) vs arm C (independent songs) paired by album brief, plus the R6-056 arc check of arm B against its shuffled-order distribution with a named order profile. No new albums are generated; outputs are reused by hash", ["research.r6_e12"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-12/result.md"], "See E12.", "See E12 null rule.", "E31 arm B and arm C outputs (by hash).",
  [("LLM?", "None; offline engines only."),
   ("Relation to E31?", "E31 owns the album-loop question (A vs B, A vs C); E12 owns only B vs C and the arc check of B, analysed once, paired by album brief, on E31's runs."),
   ("Order profile?", "`classic-v1`, named in the entry (explicit parameter, no default).")], "Experiment via the R6-002 runner reading E31's frozen outputs through the studio CLI.")

# ---------------------------------------------------------------- K integration
F(58, "Evidence bridge to the paper", "K", [R + "002"], "T1", "research-only", "offline", ["C20-R3"], [],
  ["docs/round6/results/README.md", "scripts/r6/results_registry.py"],
  "A results registry listing every E-NN with outcome, primary estimate, interval, MDE, manifest hash and the claim/reason it informs, for the research lead; null and contrary results listed like supporting ones",
  ["governance.r6_results_registry"],
  "Registry lists every E-NN entry with status (not run / mock only / mock and replay / run) and validates against result files; it renders the paper tables from result files only",
  ["docs/round6/results/registry.json"], "Behaviour: results flow to the paper without selection.",
  "An entry with a run result is missing or its outcome differs from the result file.",
  "Result files.", [("Who edits the paper?", "Only the research lead.")], "Python with `python -I`.")

F(59, "Round 6 scripted journeys", "K", [R + "007", R + "008", R + "025"], "T1", "build", "offline", [], [],
  ["tests/journeys/r6/"],
  "End-to-end CLI and MCP journeys: brief to plan to song, adherence, screen, reproduce, export report, promote; offline",
  ["cli.r6_journeys"], "All journeys pass offline with zero outbound connections",
  ["journey transcripts"], "Behaviour: instruments work together.", "Any journey fails.",
  "R6-004 briefs.", [("GUI?", "Not in scripted journeys; covered by existing UX tests.")], "Tests only.")

# Predecessors of R6-060 are computed by build_proposal.finalize_integration over ALL features (base and blocks): every
# feature except R6-001 and except any feature that is itself a descendant of R6-060. The list below is a placeholder.
F(60, "Round 6 integration and reconciliation", "K",
  [R + "002"], "T1", "build", "offline", [], [],
  ["docs/round6/", ".autonomy/"],
  "Full gate, evidence index, owner review file, reconciliation of every Round 6 record and the Round 6 evidence release: every paper reason mapped to its experiment result or tested instrument, results rendered into the paper tables by R6-058; every experiment ran on its mock, offline or recorded-data arms, and every replay-gated readiness entry reports its coverage table and its outcome (`not_estimable` with reason when the E33 gate is not met); optional extensions are listed as not run",
  ["governance.", "docs."], "Full gate green; every Round 6 record passed or not_applicable with reason; no record blocked; every experiment has a result file with outcome",
  ["docs/round6/final-reconciliation.md"], "Behaviour: the round closes honestly.",
  "A record is marked passed without its evidence.", "-",
  [("Optional extensions?", "Listed as not run; they are outside the Round 6 pass and never block a record.")], "Lead-only.")

# ---------------------------------------------------------------- review follow-up (new ids R6-198..R6-201)
F(198, "E56 observational re-analysis of the MG-286 recorded arms", "G",
  [R + "002", R + "007", R + "009", R + "011", R + "061"], "T4", "experiment", "offline",
  ["C05-R1", "C01-R2", "C02-R4", "C11-R1"], ["E56"],
  ["tests/r6/e56/", "docs/round6/results/E-56/"],
  "Run E56 through the studio CLI (R6-061) on data that already exist, with no provider call: the MG-286 real-model cells for prompts P001..P030 in .autonomy/evidence/MG-286/real-claude-20261201T2103Z/ (cells.jsonl with 56 claude-direct-mgl, 55 claude-tools and 54 A4 cells; mgl/ with 54 claude-direct-mgl and 55 claude-tools accepted MGL files; wire.jsonl and result.json for metadata) and .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/ (cells.jsonl with 59 local-llm and 59 local-llm-tools cells; mgl/ with 46 local-llm and 28 local-llm-tools accepted MGL files), plus .autonomy/evidence/MG-286/real-comparative-report-20261202.json and real-run-meta.json for the recorded budget, and the prompt set in docs/benchmarks/round2-comparative-tuning.json. Each MGL file is checked against its cell's mgl_sha256, re-realised with the cell seed (`studio reproduce`, R6-009) and compared with the recorded midi_sha256, then scored with `studio adherence` (R6-007) against the prompt's checkable fields; the A4 cells (claude-direct-mgl plan plus the offline MG-281 refinement, no further request) are re-derived offline with `studio lab` (R6-011) and compared with their recorded midi_sha256. Observational: a recorded-arm comparison paired by prompt, not RQ01 and not a new sample",
  ["research.r6_e56"],
  "Registered analysis ran on the stored MG-286 cells with zero provider calls and zero outbound connections; integrity table (mgl_sha256 and midi_sha256 matches per arm) and result recorded with manifest and the stated limits",
  ["docs/round6/results/E-56/result.md", "manifest.json", "attempts.jsonl", "integrity.json"],
  "See E56.", "See E56 null rule.",
  "Stored MG-286 evidence (read-only; files listed in the scope) and docs/benchmarks/round2-comparative-tuning.json; no new data.",
  [("Failed cells?", "Kept: a failed cell (no accepted plan) counts as a failure for the validity outcome; adherence is complete-case with the failure count per arm stated."),
   ("MGL hash mismatch?", "The file is excluded and listed; no repair."),
   ("Claude vs Qwen?", "Descriptive only: different runs, dates, budgets and configurations; no test across providers."),
   ("Unequal seeds?", "Unit = prompt (mean over the seeds present); Claude cells use seeds 2026 and 7, Qwen cells 2026, 7 and 99 unevenly; seed counts per prompt are reported.")],
  "Experiment via the R6-002 runner calling only the studio CLI (reproduce, adherence, lab); reads committed evidence only.")

F(199, "Metric validity surfaces: studio, MCP catalog and GUI tooltip", "B", [R + "006", R + "061"], "T2", "build", "offline",
  ["C13-R1"], [],
  ["src/cli/studio_metric_cards.cpp", "src/mcp/catalog.cpp", "src/gui/compare_metrics_panel.cpp"],
  "Show the R6-006 MetricCard (construct, evidence status, reference, failure modes, `diagnostic, not quality`) in `midigenesis_ws studio metrics card <id> --json` and beside every metric value the studio family prints (R6-061 conventions), in the MCP metrics catalog (src/mcp/catalog.cpp) and as tooltip text in the existing evaluation view (src/gui/compare_metrics_panel.cpp); reads the card from the registry only, no second copy",
  ["cli.r6_studio_metric_card", "mcp.r6_metrics_catalog_validity", "ux.r6_metric_tooltip"],
  "Every metric's card appears in the studio output, the MCP catalog and the tooltip with identical text; a metric marked `unchecked` shows `unchecked` everywhere",
  ["cli.r6_studio_metric_card golden JSON"],
  "Behaviour: the validity status is visible wherever a metric value is shown (C13-R1).",
  "A surface shows a status that differs from the registry card, or omits it.",
  "Registry cards from R6-006.",
  [("GUI change?", "Tooltip text only in the existing evaluation view; keyboard focus shows the same text; no colour-only cue."),
   ("Command location?", "A studio handler file collected by the studio_*.cpp glob; no CMake edit.")],
  "Thin surfaces: mg_studio_cli handler (Qt-free), mg_mcp catalog (links mg_core only), and Qt only for the tooltip.")

F(200, "Boundary-aware melody engine", "C", [R + "013", R + "014"], "T7", "build", "offline", ["C02-R3", "C17-R3"], [],
  ["src/generators/melody.cpp"],
  "The melody (lead) engine family uses the R6-013 position-in-form cue to place closing tones and longer final notes at section ends, as an opt-in, deterministic mode; it may not call the R6-014 seam metric functions or the cadence classifier (held-out measures for E17)",
  ["core.r6_boundary_melody", "governance.r6_boundary_engine_heldout"],
  "Mode is opt-in and deterministic per seed; songs with the mode off keep their hashes; a governance check finds no call from src/generators to the seam metric or cadence classifier functions",
  ["core test report"],
  "Behaviour: the melody engine can respond to section boundaries without seeing the measures that judge it (C02-R3, C17-R3).",
  "The mode changes output when off, or the engine reads a held-out measure.",
  "R6-004 songs.",
  [("Default on?", "Opt-in until E17 reports."),
   ("One family only?", "Yes; the transition family is a separate feature.")],
  "mg_core generators (Qt-free); historical fixture hashes preserved when the mode is off.")

F(201, "Boundary-aware transition engine", "C", [R + "013", R + "014"], "T7", "build", "offline", ["C02-R3", "C17-R3"], [],
  ["src/generators/transition_generation.cpp"],
  "The transition engine family uses the R6-013 position-in-form cue to shape fills and pickups into section boundaries, as an opt-in, deterministic mode; it may not call the R6-014 seam metric functions or the cadence classifier (held-out measures for E17)",
  ["core.r6_boundary_transitions"],
  "Mode is opt-in and deterministic per seed; songs with the mode off keep their hashes; no call from the engine to a held-out measure",
  ["core test report"],
  "Behaviour: transitions can respond to section boundaries without seeing the measures that judge them (C02-R3, C17-R3).",
  "The mode changes output when off, or the engine reads a held-out measure.",
  "R6-004 songs.",
  [("Default on?", "Opt-in until E17 reports."),
   ("One family only?", "Yes; the melody family is a separate feature.")],
  "mg_core generators (Qt-free); historical fixture hashes preserved when the mode is off.")
