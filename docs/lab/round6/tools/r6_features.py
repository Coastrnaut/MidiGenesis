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
    "G": "Round 6 provider fault injection and revision strategies",
    "H": "Round 6 telemetry and privacy",
    "I": "Round 6 metric and selection honesty",
    "J": "Round 6 plan ablation and album",
    "K": "Round 6 integration",
}

THEMES = {
    "T1": "Experiment harness and evidence flow",
    "T2": "Research instruments in CLI and MCP",
    "T3": "Plan ablation suite (offline)",
    "T4": "Provider fault injection, re-check gate and revision strategies",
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
      hyp, null, fixtures, clarify, plan, blocker=None, optional=False):
    FEATURES.append(dict(
        n=i, name=name, phase=PH[ph], preds=preds, theme=theme, kind=kind, cost=cost, reasons=reasons,
        experiments=exps, files=list(dict.fromkeys(files)),  # RP-182: merged modules listed once
        scope=scope, tests=tests, accept=accept, evidence=evidence, hyp=hyp,
        null=null, fixtures=fixtures, clarify=clarify, plan=plan, blocker=blocker, optional=optional))


R = "R6-"
FIX = "frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest)"

# ---------------------------------------------------------------- shared rule text (blind review 4, 2026-12-03)
# One source for every sentence that several features, the plan and the conventions must state word for word.
ENG = "docs/lab/engineering/rounds/round6"  # engineering outputs: results/, evidence-build.json, id-map.json, ...
AUTOCREATOR = "docs/lab/engineering/autocreator.md"
MAIN = "{main}"  # placeholder for the main checkout (preamble P1), where the shared gitignored outputs live (RP-171 F4)
EVIDENCE_ROOT = MAIN + "/out/r6-evidence/<commit>"
HOLDOUT_DIR = MAIN + "/out/r6-holdout/"
# The runner and the freeze identify a tree by its `midigenesis --version --json` (R6-003), RP-171 F2.
TREE_CHECK = ("the `--version --json` of every CLI it calls in that tree (midigenesis, midigenesis_ws and "
              "midigenesis_ws_mcp through R6-003, midigenesis_studio_core through R6-061): source commit, compiler "
              "full version, /fp mode, build type and Qt flag, each equal to the tree's record")
# Field labels of every experiments-r6.md entry; build_proposal.FIELDS must list exactly these (RP-171 F14).
ENTRY_FIELD_LABELS = ["Research question", "Claims and reasons", "Evidence weight", "Claim family (Holm)",
                      "Claim reasons it may move", "Features", "Design (arms, baselines, ablations)",
                      "Build configuration per arm", "Units, sample size and power or precision", "Primary metric",
                      "Secondary metrics", "Analysis plan", "Methods (R6-127 ids)", "Fallback method",
                      "Support predicate", "Stopping rule", "Exclusion rules", "Seeds and pinning", "Cost class",
                      "Falsifier", "Back to the paper if supported", "Back to the paper if null",
                      "Back to the paper if contrary"]
ENTRY_FORM = "%d-field" % len(ENTRY_FIELD_LABELS)
KEY_PARSER_OWNER = "R6-246"
PROCESS_TOOLING = "R6-250"  # RP-167 process tooling, same early batch as the goldens feature
GOLDENS = "R6-249"  # stable goldens (RP-170); precedes every build feature that edits tests (RP-171 extra scope)
# Studio steps of experiments that RP-169 found without a named command (U2-U7); each fragment must appear in the
# text of a build feature in the experiment feature's predecessor closure (validator) and is rendered into the plan.
STUDIO_STEPS = {
    "E04": ["studio lab plant", "studio lab detect"], "E07": ["studio reproduce"],
    "E10": ["midigenesis campaign ... --guard on|off"], "E11": ["studio lab rank"], "E13": ["studio audit export"],
    "E17": ["studio reproduce --engine-mode boundary-aware", "studio analyze"], "E31": ["studio lab detect"],
    "E32": ["studio lab plant"], "E43": ["studio lab plant"], "E47": ["studio lab plant"], "E51": ["studio lab plant"],
}  # merges fix/r5-prompt-key-parser before the freeze (RP-171 F1)
# Named build configurations of the evidence build; every experiment entry declares one per arm.
CONFIGS = {
    "release": ("windows-msvc-release (configure `cmake --preset windows-msvc -B <tree>`, build `cmake --build <tree> "
                "--config Release`; midigenesis_ws, midigenesis, midigenesis_ws_mcp)"),
    "core-release": ("windows-msvc-core-release (configure `cmake --preset windows-msvc-core -B <tree>`, build "
                     "`cmake --build <tree> --config Release`; Qt-free core tree; studio commands through "
                     "midigenesis_studio_core)"),
    "fp-fast-probe": ("windows-msvc-release with /fp:fast (configure `cmake --preset windows-msvc -B <tree>` in a "
                      "fresh directory with the environment variable CXXFLAGS=/fp:fast, which CMake appends to the "
                      "default flags at the first configure; build as release; the build presets cannot be used "
                      "because release and fp-fast-probe share the configure preset's binaryDir; the E01 ablation "
                      "tree; never used by any other arm)"),
}
BACKING_RULE = ("A claim reason counts as newly backed only through a `contrast` entry with a claim family that lists "
                "the reason in its moves and whose support predicate holds on the Holm-adjusted p")
HOLM_M = ("Holm's m is the preregistered number of members: a member that ended not_run or not_estimable counts with "
          "p = 1 and is named")
# Frozen round-level threshold (lead, after RP-175); the same text everywhere it appears (validator rule).
ROUND_THRESHOLD = ("at least six reasons newly backed (RP-175 expects about 6-8 non-trivial primaries to pass)")
HOLM_ROUND = ("Any round-level statement (the frozen round-level threshold: " + ROUND_THRESHOLD + ") uses Holm across all registered "
              "primaries (m = the number of registered primaries with a claim family); the per-reason families stay "
              "as they are")
REUSE_KEY = ("entry sha256, evidence source commit, preset, compiler full version, seeds, fixture-set hash, the commit "
             "of the driving tree, the sha256 of scripts/experiments/** and the runner version (never on binary sha256: MSVC "
             "binaries embed paths and link timestamps)")
KEY_PARSER = ("two prompt-parser branches are explicit pre-freeze inputs: fix/r5-prompt-key-parser (commit 4effd7d0: "
              "30/30 tuning prompts parse a key instead of 18/30, a bare tonic is major unless m or min follows, an "
              "unstated key prints the notice 'key not stated; using <key> (default of preset X)'; the MG-286 "
              "benchmark stays pinned to PromptKeyGrammar::Round1) is merged into main before the freeze by " + KEY_PARSER_OWNER + ", and "
              "fix/r5-prompt-tempo-parser (tempo parsing with an announced default) is either merged into main or "
              "excluded; evidence-build.json records `prompt_key_parser_fix: merged` with its merge commit and "
              "`prompt_tempo_parser_fix: merged` or `excluded` with the commit checked (copied from " + ENG + "/parser-inputs.json "
              "of " + KEY_PARSER_OWNER + "), and the freeze refuses while "
              "either branch is neither merged nor excluded")
PTEXT_GRAMMAR = ("The parser-only P-text proxy runs under the prompt grammar of the evidence build (key-parser fix "
                 "merged; tempo-parser fix as evidence-build.json records it), never PromptKeyGrammar::Round1, and the "
                 "result names that grammar; pinned-build P-text counts are never reused. At the pinned build the "
                 "P-text proxy scored 1/30 on tempo and 20/30 on key, so the proxy baseline changes after the freeze")
NO_NEW_EXIT = "no new codes; verdicts go in result.outcome"

# ---------------------------------------------------------------- A bootstrap and harness
F(1, "Round 6 tooling bootstrap", "A", ["MG-643"], "T1", "research-only", "offline", [], [],
  [AUTOCREATOR, ENG + "/", "scripts/ledger.py", "scripts/final_reconcile.py"],
  "Lead feature (exempt from P2's ban on writes to shared state: it extends .autonomy/ledger.json, the evidence index and the owner review by design). Archive the Round 5 plan, make the Round 6 plan active in " + AUTOCREATOR + ", extend the ledger with the Round 6 records (`ledger.py extend --round 6`) from docs/lab/round6/ledger-proposal.json with MG IDs assigned and proposal-only keys stripped or kept as notes, write " + ENG + "/id-map.json (every R6 id mapped to its MG id, one entry per feature, so result files, prompts and the paper can cite either, plus the sha256 of docs/lab/round6/experiments-r6.md as the preregistration freeze reference), Spec Kit binding, evidence index, owner review, handoff and final reconciliation scope. Engineering outputs of the round (results/, evidence-build.json, id-map.json, claim-table-rules.md, evidence-release/, ledger-append.json, final-reconciliation.md) live under " + ENG + "/; the research plan, prompts and preregistration stay in docs/lab/round6/. A governance check finds no reference to the retired docs/round6/ path, no reference to the active plan other than " + AUTOCREATOR + ", and no engineering output path under docs/lab/round6/",
  ["governance.", "docs."],
  "All prior records unchanged; the Round 6 records are pending with predecessors mapped to MG IDs; id-map.json maps every R6 id to exactly one MG id and back and records the sha256 of experiments-r6.md; every governance and docs check green",
  [ENG + "/ledger-append.json", ENG + "/id-map.json", ".autonomy/evidence/<MG>/owner-review.md"],
  "Behaviour: the ledger accepts the Round 6 records without changing any historical record.",
  "Any historical record changes, or any Round 6 record fails `ledger.py validate`.",
  "docs/lab/round6/ledger-proposal.json, docs/lab/round6/prompts.md, docs/lab/round6/experiments-r6.md, docs/lab/round6/round6-plan.md (read-only inputs)",
  [("Keep the proposal-only keys?", "Move them into `notes` as one line each; keep `speckit_prompts` as a note so agents find their prompts."),
   ("Copy experiments-r6.md?", "No: it already lives at docs/lab/round6/experiments-r6.md and is never copied onto itself; its sha256 is recorded in " + ENG + "/id-map.json as the preregistration freeze reference.")],
  "Governance-only, run by the lead: Python under scripts/ with `python -I`, no C++ or CMake, so the Qt-free core is untouched; follow the Round 5 bootstrap (MG-612) pattern: `ledger.py extend` applies the proposal records once, maps R6 ids to MG ids and moves proposal-only keys into notes. Tests are the existing governance and docs checks plus a check that every historical record is byte-identical, that no Round 6 text names the retired docs/round6/ path, that every reference to the active plan is " + AUTOCREATOR + " and that the engineering outputs are under " + ENG + "/.")

F(2, "Preregistered experiment runner", "A", [R + "001", R + "003", R + "061"], "T1", "build", "offline", ["C20-R3"], [],
  ["scripts/experiments/", "tests/r6/runner/", "docs/lab/engineering/rounds/round6/claim-table-rules.md"],
  "One runner for every Round 6 experiment: reads the frozen entry E-NN from docs/lab/round6/experiments-r6.md, refuses to start when the entry's sha256 differs from the registered hash, writes a run manifest (entry hash, evidence source commit, preset, compiler full version and flags, engine version, seeds, fixture-set hash, start and end UTC; binary sha256 recorded as informational only), an attempt log with every exclusion and exit code, a deviation log, and a result file with the primary metric, interval, minimum detectable effect and an explicit `outcome: support|null|contrary|not_estimable|not_run`; `not_estimable` (the data the primary needs do not exist or a declared data gate was not met, for example no recorded responses for an arm; the source census of the recorded-plan corpus loader is the reason) and `not_run` (the runner refused to run the analysis, with a reason code such as `not_run: method_not_validated`, or an optional entry was not run) carry a reason and are never rendered as null or as 'not distinguished'. Before a confirmatory run (an entry whose primary is an inferential test, not a census) the runner checks every statistical method the entry names against the validated-methods list scripts/experiments/validated_methods.json, which the statistics-library validation feature (R6-127: unit tests against published reference values plus one cluster-bootstrap coverage simulation) writes; a method that is absent or marked failed is refused (`not_run: method_not_validated`, with the method named) and the entry's pre-named fallback method is used only as a logged deviation; censuses skip the check. The runner records each entry's `weight`, `family`, `moves`, `methods`, `fallback` and `support_rule` in the manifest and the raw p of each inferential primary only: it never computes Holm (Holm is computed once, in the evidence pack R6-090, over each family's preregistered members, so no recorded outcome flips when another entry finishes; " + HOLM_M + "). Evidence build: the runner takes `--bin-root " + EVIDENCE_ROOT + "` (the tree R6-230 built from a detached worktree at the freeze commit, with one subdirectory per named configuration: release, core-release, fp-fast-probe) and, before a registered run (not a dry or mock run), runs " + TREE_CHECK + " and refuses the run as `not_run: wrong_build` unless source commit, configuration (build type, /fp mode, Qt flag) and compiler version equal the R6-230 record in " + ENG + "/evidence-build.json (never matched on binary sha256); each arm uses the configuration its entry declares. Claim-table rules: this feature freezes docs/lab/engineering/rounds/round6/claim-table-rules.md (sha256 recorded in the runner's frozen file before any registered run): the support threshold per entry is its `support_rule`; per reason, `newly backed` needs at least one contrast entry with that family whose rule holds on the Holm-adjusted p and no contrast entry of that family whose outcome is contrary; any contrary outcome gives `measured: contrary`; only null outcomes give `measured: null`; census, check, by_construction and reanalysis entries never change a status; the round-level threshold (" + ROUND_THRESHOLD + ") is frozen in the same file with its multiplicity rule: " + HOLM_ROUND + "; " + HOLM_M + "; the runner refuses a registered run while the rules file is missing or its hash differs. The runner records compiler full version and flags from R6-003's `midigenesis --version --json`",
  ["governance.r6_runner", "governance.r6_runner_method_gate", "governance.r6_runner_raw_p_only", "governance.r6_runner_wrong_build", "governance.r6_runner_bin_root", "governance.r6_claim_table_rules_frozen", "governance.r6_runner_refuses_changed_hash", "governance.r6_runner_null_report",
   "governance.r6_stats_parity", "core.r6_stats_parity_reference"],
  "Runner refuses a changed entry hash; manifests carry all listed fields; a planted null fixture produces outcome=null with the MDE stated; a planted no-data fixture produces outcome=not_estimable with its reason and never the null wording;  a planted confirmatory entry naming a method absent from validated_methods.json is refused as `not_run: method_not_validated` with the method named; the result file of a planted inferential entry holds its raw p and no Holm-adjusted value; a planted registered run on binaries from another source commit is refused as `not_run: wrong_build`; a `--bin-root` whose tree's `midigenesis --version --json` reports another commit, configuration or compiler version is refused the same way; a registered run without the frozen claim-table-rules.md is refused; the Python statistics equal the paired_stats.h values on the shared parity fixtures; tests named here pass",
  ["scripts/experiments/run_experiment.py", "tests/r6/runner/fixtures/", ".autonomy/evidence/<MG>/runner-selftest.json"],
  "Behaviour: every Round 6 run is reproducible from its manifest and cannot silently change its analysis after data are seen.",
  "The runner accepts a modified entry, or a result file lacks outcome, interval or MDE.",
  "Synthetic entries and outcomes in tests/r6/runner/fixtures/ (no music needed).",
  [("Python or C++?", "Python with `python -I`, invoking the shipped binaries; it adds no dependency beyond the standard library."),
   ("Where do results go?", "docs/lab/engineering/rounds/round6/results/E-NN/ (result.md, manifest.json, attempts.jsonl, deviations.md) plus .autonomy/evidence/<MG>/."),
   ("Which statistics implementation is the reference?", "The shipped C++ include/midigenesis/analysis/paired_stats.h is the reference for semantics: Wilcoxon signed-rank drops zero differences, uses mid-ranks and the exact conditional null distribution of the doubled ranks up to kExactLimit (300) non-zero pairs and the tie- and continuity-corrected normal approximation above; Holm (used once, by R6-090, not by the runner) is step-down with ties ordered by input position; percentile intervals use quantile7 (Hyndman-Fan type 7); the rank-biserial bootstrap counts resamples without a non-zero difference as r = 0. The Python code starts from a copy of docs/lab/paper/exp/stats.py (wilson, mcnemar_exact, holm, spearman, kendall_tau_b, bootstrap_ci; copied, never imported from docs/lab) and is aligned to paired_stats.h where they differ (stats.py's bootstrap_ci takes index percentiles, not quantile7); every difference is listed in scripts/experiments/README.md."),
   ("Imports under `python -I`?", "`-I` removes the script directory from sys.path, so every entry script inserts its own directory explicitly (`sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))`) before `import stats`, as the existing scripts do; a governance test runs the runner with `python -I` from another working directory.")],
  "Script-only plus ctest registration. Statistics helpers (Wilson, percentile bootstrap 10,000 resamples with seed 20261203 and quantile7 percentiles, Holm, Wilcoxon signed-rank, exact McNemar, Spearman with bootstrap CI) live in the package scripts/experiments/stats.py (no scripts/experiments/stats.py module, so later features such as R6-121 extend the package instead of converting a module). Parity: a small test executable (tests/r6/runner/stats_parity.cpp, links mg_core only) writes paired_stats.h results for shared fixture vectors to JSON and governance.r6_stats_parity compares the Python results with them; further reference values come from published worked examples, not from values computed by hand.")

F(3, "Build provenance in manifests and per-revision engine version", "A", [R + "001"], "T6", "build", "offline",
  ["C19-R1", "C20-R1"], [],
  ["src/workspace/revision_provenance.cpp", "include/midigenesis/workspace/revision_provenance.h", "src/cli/version_cli.cpp", "src/CMakeLists.txt", "src/cli_ws/main.cpp", "src/cli_ws/mcp_main.cpp"],
  "Record compiler full version, /fp mode, build type and engine version on every committed workspace revision (not only per workspace) and print them, together with the source commit (captured at configure time with `git rev-parse HEAD`, suffixed `-dirty` for a modified tree and `unknown` outside git; evidence builds configure fresh, so it is exact there) and the Qt flag (MIDIGENESIS_BUILD_QT), from `--version --json` of every CLI that the R6-002 runner and the R6-230 `--bin-root` check call (midigenesis, midigenesis_ws and midigenesis_ws_mcp here, through one Qt-free helper; R6-061 gives midigenesis_studio_core the same flag with the same helper; RP-169); every reproduce and export manifest carries them. `midigenesis` lists its sources explicitly (`add_executable(midigenesis cli/main.cpp cli/mgl_cli.cpp cli/judge_cli.cpp cli/listen_cli.cpp)` in src/CMakeLists.txt), so this feature appends src/cli/version_cli.cpp to that list; the existing link check (`midigenesis` links exactly mg_core) stays unchanged",
  ["core.r6_revision_provenance", "cli.r6_version_json"],
  "Each new revision stores compiler, /fp, build type and engine version; old revisions read as `unknown` without migration errors; `midigenesis --version --json`, `midigenesis_ws --version --json` and `midigenesis_ws_mcp --version --json` print the same four fields plus the source commit and the Qt flag; a tree configured with uncommitted changes reports the `-dirty` commit",
  ["fixture project with revisions from two builds", "cli.r6_version_json output"],
  "Behaviour: a result can name the build that made each revision (C19-R1, C20-R1).",
  "Any revision written after the change lacks a field, or a pre-change project fails to open.",
  "Existing workspace fixtures; a two-build fixture made by rewriting the provenance field in a copy.",
  [("Schema migration?", "Additive column with default `unknown`; schema version bump recorded; old projects open read-write."),
   ("Where does the compiler string come from?", "CMake-generated header with CMAKE_CXX_COMPILER_ID/VERSION and the /fp flag; Qt-free.")],
  "Core change in mg_core (Qt-free): revision_provenance.cpp adds the four fields to every committed revision with an additive schema migration, and CMake generates the provenance header (compiler id and version, /fp flag, build type) at configure time; version_cli.cpp is a legacy-CLI handler that links only mg_core. Core tests write revisions from two fixture builds and open a pre-change project; a CLI test checks the four JSON fields.")

F(4, "Frozen brief and fixture sets", "A", [R + "001", R + "245"], "T1", "research-only", "offline", [], [],
  ["tests/fixtures/r6/"],
  "Create the frozen inputs every experiment uses: 24 prose briefs from the seed family 20261203 (8 genres x 3 stacked-constraint levels, paraphrased, not the X2 template), 24 independent MGL songs written for the project (no copied music, no artist imitation), the planted-transform seed list, and a manifest with sha256 per file and for the set. Authorship is declared: the songs and briefs are written by a Claude Code agent session, so they are LLM-written plans; the manifest records the session's model id and date, and every entry that uses them says so. A second, independent fixture set (M9, the sealed holdout) is not written here: the sealed holdout authoring feature R6-245 (a fresh agent without access to the instruments) writes its 12 briefs and 12 MGL songs and commits only tests/fixtures/r6/holdout/sealed.sha256 before batch 5; this feature lists that hash file in the manifest without reading the sealed files, and R6-235 unseals them after the R6-230 evidence build freeze for E63 and E43",
  ["governance.r6_fixture_manifest"],
  "Manifest hashes match; the manifest lists the R6-245 sealed.sha256 file by hash and no sealed holdout file is in the repository; every brief states tempo, metre, key, length and section targets as checkable fields alongside its prose, in a sidecar valid against the R6-245 schema tests/fixtures/r6/brief-targets.schema.json; no fixture is derived from a copyrighted song",
  ["tests/fixtures/r6/manifest.json", "tests/fixtures/r6/README.md (provenance per file)"],
  "Behaviour: experiments share one frozen, provenance-recorded input set.",
  "A fixture changes after any registered run without a deviation entry.",
  "Written for the project; provenance note per file.",
  [("Who writes the songs?", "The feature agent, using MGL and offline engines; each file records how it was made."),
   ("Brief targets?", "Each brief has a JSON sidecar with explicit checkable targets (tempo, metre, key, length, sections) used by the adherence instrument."),
   ("Independent fixtures?", "The sealed holdout set is R6-245's: a fresh agent with no access to the instruments writes it and commits only its hashes, so the main set and the instruments cannot be tuned to it; R6-235 unseals it after the evidence build freeze; no lead step is involved.")],
  "Data and docs only: tests/fixtures/r6/ holds the briefs with JSON target sidecars, the MGL songs and the planted-transform seed list, each with a provenance note. No C++ or CMake change, so the Qt-free core is untouched. The governance check recomputes every sha256 with `python -I` and fails on any mismatch with manifest.json.")

# ---------------------------------------------------------------- evidence build freeze (review 3 F1, review 4)
# Predecessors: build_proposal.finalize_freeze generates the list: every non-optional pre-freeze feature that changes a
# build (src/, include/, a CMakeLists file or the presets), plus the operator client features of T30 (R6-181, R6-182,
# R6-184, R6-185, R6-196) and the sealed holdout authoring R6-245, so the desktop operator client exists before the
# registered runs. Every experiment feature depends on R6-230. The list below is the minimum.
F(230, "Evidence build freeze", "A", [R + "001", R + "002", R + "003", R + "004"], "T1", "build", "offline",
  ["C20-R1", "C20-R4"], [],
  [ENG + "/evidence-build.json", "scripts/experiments/evidence.py", "tests/r6/evidence_build/"],
  "The phase boundary between building and running: after every pre-freeze feature that changes a build has merged "
  "(the generated predecessor list), build ONCE from a detached worktree at the freeze commit (never from a feature "
  "slot) into " + EVIDENCE_ROOT + "/{release,core-release,fp-fast-probe}, one directory per named configuration "
  "(release: " + CONFIGS["release"] + "; core-release: " + CONFIGS["core-release"] + "; fp-fast-probe: " +
  CONFIGS["fp-fast-probe"] + "), and record " + ENG + "/evidence-build.json: freeze commit, per configuration the "
  "preset, extra flags, compiler full version and flags and engine version string as reported by the tree's "
  "`midigenesis --version --json` (R6-003), the bin-root path, the fixture-set hash (R6-004 manifest), the sealed holdout hash "
  "file of R6-245, the input decisions for the prompt-parser branches (" + KEY_PARSER + "), and the binary sha256 "
  "values (informational only: MSVC binaries embed paths and link timestamps). Every experiment feature runs its "
  "registered run only on these binaries: the R6-002 runner takes `--bin-root " + EVIDENCE_ROOT + "`, checks each "
  "tree's `midigenesis --version --json` against the record and refuses another commit, configuration or compiler version as "
  "`not_run: wrong_build`; each entry declares the configuration of each arm. The freeze commit is the main commit "
  "merged at Step 0 once every generated predecessor has merged (this feature's own commits change no build input). Mock and dry runs before the freeze "
  "are allowed and are not of record. Reuse checks (R6-090) match on " + REUSE_KEY + ". A build-changing feature "
  "after the freeze needs a new freeze and a rerun of every registered entry, recorded as a deviation",
  ["governance.r6_evidence_build_record", "governance.r6_evidence_build_after_products",
   "governance.r6_evidence_build_configurations"],
  "evidence-build.json lists every field for the three named configurations; the freeze commit descends from the "
  "merge commit of every predecessor of this feature in the ledger, all of them checked "
  "(governance.r6_evidence_build_after_products reads the full generated list, not a sample); the binaries were "
  "built from a detached worktree at the freeze commit, never in a slot; `prompt_key_parser_fix` is `merged` or "
  "`excluded`; a planted manifest from another commit is refused by the runner as `not_run: wrong_build`; a rebuild "
  "of the recorded commit and configuration with the same compiler version is accepted although its binary sha256 "
  "differs; the fp-fast-probe tree reports /fp:fast in its compile flags and the other two do not; "
  "governance.r6_evidence_build_record fails when a commit after the freeze commit changes a build input (src/, "
  "include/, cmake/, any CMakeLists.txt outside tests/, CMakePresets.json) and no newer record exists",
  [ENG + "/evidence-build.json", ".autonomy/evidence/<MG>/evidence-build-check.json"],
  "Behaviour: every registered Round 6 number comes from one recorded build, so results are comparable and no "
  "experiment runs on a build that later features still change.",
  "A registered run is accepted on a build other than the recorded one, a predecessor's merge commit is not an "
  "ancestor of the freeze commit, or a build-changing feature merges after the freeze without a new freeze.",
  "A detached worktree at the freeze commit; R6-003 version output; the R6-004 manifest; the R6-245 sealed.sha256.",
  [("Why freeze?", "Engine-changing features (for example R6-013 CADENCE, R6-015 energy, R6-200, R6-201, R6-224) "
    "would otherwise land between registered runs, so entries would measure different builds."),
   ("Match on binary sha256?", "No: MSVC binaries embed paths and link timestamps, so the match is source commit, "
    "configuration and compiler version; the sha256 is recorded for information."),
   ("Why a detached worktree and not a slot?", "Slot builds serve feature development only (preamble P3); an "
    "evidence binary built in a slot could carry a slot's local state, so P6 forbids it."),
   ("Who records it?", "The feature agent, after every generated predecessor has merged; the lead runs one gate on "
    "that commit.")],
  "Script plus record: a stdlib script (`python -I`) creates the detached worktree at the freeze commit, configures "
  "and builds the three named configurations into " + EVIDENCE_ROOT + "/ (belownormal, -j 8), reads each tree's "
  "`midigenesis --version --json`, git and the R6-004 manifest and writes evidence-build.json; no product C++ or CMake change, so "
  "the Qt-free core is untouched. Tests plant manifests from another commit, a rebuilt binary with a different "
  "sha256 and a ledger whose predecessor merge is missing from the freeze ancestry, and check refusal and acceptance.")

# ---------------------------------------------------------------- B instruments
F(5, "Registry-wide metric report engine and seed variance", "B", [R + "001", R + "061"], "T2", "build", "offline",
  ["C03-R3", "C20-R2", "C13-R4"], [],
  ["src/analysis/registry_report.cpp", "include/midigenesis/analysis/registry_report.h", "src/cli/studio_analyze_seeds.cpp"],
  "Own the metric engine behind every registry-wide report: a Qt-free mg_core API that evaluates every registered metric (118 on 1e7fa694; Round 5 mismatch item 13 widens the legacy `midigenesis analyze` output, so this feature builds on that output instead of a 39-metric list) with its family and unknown status, and a seed-variance aggregation that regenerates N seeds for a generator spec and reports per-metric mean, SD and a percentile bootstrap interval. The only new command is `midigenesis_ws studio analyze seeds --spec <generator spec> --n N --json` (R6-061 conventions; file src/cli/studio_analyze_seeds.cpp, collected by the studio_*.cpp glob). `studio analyze --all` is not built here: R6-069 exposes this engine in the studio family (one implementation, no second `analyze --all`); the legacy `midigenesis analyze` stays unchanged",
  ["core.r6_registry_report", "core.r6_seed_variance", "cli.r6_studio_analyze_seeds"],
  "The engine reports every metric in the registry (count equals registry size); `studio analyze seeds --n 5` output is byte-identical across two runs; unknown values are labelled, never zero; no `analyze --all` code path exists outside this engine",
  ["cli.r6_studio_analyze_seeds golden JSON", "core.r6_registry_report count log"],
  "Behaviour: the whole registry and seed variance are reachable through one engine and the studio CLI (C03-R3, C20-R2).",
  "Count differs from the registry, a metric is silently dropped, or a second registry-wide evaluation path exists.",
  "Existing engine fixtures.",
  [("Output format?", "The R6-061 JSON envelope; result schema in docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md."),
   ("Bootstrap seed?", "20261203, 10,000 resamples, quantile7 percentiles, recorded in the output."),
   ("`midigenesis analyze --all` alias?", "Not added; experiments call only `midigenesis_ws studio ...`, and the legacy command keeps its current output so existing scripts do not change.")],
  "mg_core engine (Qt-free, no I/O) over the existing metric registry (src/analysis/metric_registry.cpp); thin studio handler in mg_studio_cli registered in the R6-061 command table.")

F(6, "Per-metric validity record (MetricCard data)", "B", [R + "001"], "T2", "build", "offline", ["C13-R1"], [],
  ["src/analysis/metric_registry.cpp", "include/midigenesis/analysis/metric_registry.h", "docs/lab/engineering/rounds/round6/metric-validity.md"],
  "Add one `MetricCard` struct to the metric registry (src/analysis/metric_registry.cpp and its header; not src/analysis/metric_validity.cpp, which is the MG-287 validity harness) and fill it for every registered metric: construct, evidence status (checked / literature-only / unchecked), reference used, known failure modes and `diagnostic, not quality`. This is the only metric metadata layer: R6-138 (relation declarations) and R6-147 (documentation cards) add fields to this struct and fill them; they create no separate table. Surfaces (studio, MCP catalog, GUI tooltip) are R6-199",
  ["core.r6_metric_validity", "governance.r6_metric_validity_table"],
  "100% of registered metrics have a card; cards say `unchecked` where no check exists (no invented status); the generated docs/lab/engineering/rounds/round6/metric-validity.md equals the registry content",
  ["docs/lab/engineering/rounds/round6/metric-validity.md generated table"],
  "Behaviour: the product states per metric what has and has not been validated (C13-R1).",
  "Any metric lacks a record or claims checked status without a cited check.",
  "Registry; X6 and paper validity notes for the 5 checked metrics.",
  [("Who fills the records?", "The feature agent, only from status already stated in docs/lab/paper (X6 for the 5 checked metrics) and the registry itself; anything else is `unchecked`. No new literature search."),
   ("Where does the struct live?", "In metric_registry next to MetricSpec; metric_catalog.cpp reads it for export; metric_validity.cpp (mg::validity harness) is not touched."),
   ("Surfaces?", "None here; R6-199 shows the card in the studio CLI, the MCP metrics catalog and the GUI tooltip.")],
  "mg_core data only (Qt-free): the MetricCard struct sits next to MetricSpec in metric_registry.h and every registry entry fills it from status already stated in docs/lab/paper or as `unchecked`. A generator script renders docs/lab/engineering/rounds/round6/metric-validity.md from the registry with `python -I`. Core tests check that every registered metric has a card; the governance test checks the rendered table equals the registry.")

F(7, "Adherence instrument in the studio CLI and MCP", "B", [R + "001", R + "061"], "T2", "build", "offline",
  ["C01-R3", "C01-R4", "C04-R2", "C17-R3"], [],
  ["src/cli/studio_adherence.cpp", "src/mcp/evaluation_tools.cpp", "docs/lab/engineering/rounds/round6/contracts/adherence.md"],
  "Ship `midigenesis_ws studio adherence --brief <json> --plan <mgl> --score <file> --json` (R6-061 conventions; no `midigenesis` alias in Round 6: `midigenesis` keeps only its legacy commands and links exactly mg_core) and MCP `evaluate_adherence`: plan vs brief (tempo, metre, key, length, sections), score vs plan per field, realised-key estimate as a separate non-circular check, chord fit per track; per-field pass/fail plus margin. Both wrap the existing public mg_core API: promptAdherence (include/midigenesis/analysis/analysis.h) and evaluateStructureAdherence (include/midigenesis/analysis/structure_adherence.h); Round 5 (c6c4fc05, mismatch item 11) already made brief adherence reachable from the CLI and MCP (`evaluate.adherence`, MCP tool count 76) and announces a plan TEMPO/METER that diverges from the brief, so this feature extends that route with the studio command, per-field margins and the score-vs-plan check, and adds no second MCP tool when the existing one can carry the new fields. The realised-key check calls the existing `estimateKey(composition, KeyEvidence::NotesOnly)` (include/midigenesis/analysis/analysis.h, on main since b95cdac8, already used by src/analysis/structure_adherence.cpp), so no key estimator is built here; the default `KeyEvidence::NotesAndFinalChord` value (bass weighted 2.0 plus a 1.25 boost on the last chord-map root, so it reads the chord map) is reported beside it as `shipped`",
  ["cli.r6_studio_adherence", "mcp.r6_evaluate_adherence", "core.r6_adherence_planted"],
  "Planted mismatches (tempo, key, section count, chord) are each reported on the right field; the realised-key check uses KeyEvidence::NotesOnly, never the declared field and never the chord-root boost (changing only the chord map leaves it unchanged); the shipped estimate is shown separately and labelled",
  ["cli.r6_studio_adherence golden reports for planted cases"],
  "Behaviour: a user or agent can ask whether a song meets its plan and brief (C01-R3/R4, C04-R2).",
  "A planted mismatch passes, or the key check reads the declared key or the chord map.",
  "Planted variants of R6-004 songs.",
  [("Tolerances?", "Tempo exact, metre exact, key by the notes-only realised estimate with confidence, length +/- one bar; documented per field in docs/lab/engineering/rounds/round6/contracts/adherence.md."),
   ("Which key mode is the default?", "KeyEvidence::NotesOnly for the realised-key check from the first release, so no later switch is needed; the NotesAndFinalChord value is printed beside it. Key accuracy is measured later by the theory-checker block; it does not change this default."),
   ("Does it change promptAdherence or evaluateStructureAdherence?", "No; both are already public mg_core API and stay unchanged; this feature adds wrappers only."),
   ("MCP tool budget?", "Adds one read-only tool; still within the role subsets' 20-tool limit.")],
  "Thin studio handler in mg_studio_cli (src/cli/studio_adherence.cpp, collected by the studio_*.cpp glob) and an MCP tool in src/mcp/evaluation_tools.cpp (mg_mcp links mg_core only); both call the existing public mg_core adherence API and estimateKey with KeyEvidence::NotesOnly; no new core estimator.")

F(8, "Originality screen as a product command", "B", [R + "001", R + "061"], "T2", "build", "offline",
  ["C19-R2", "C19-R3"], [],
  ["src/analysis/originality_screen.cpp", "src/cli/studio_screen.cpp", "src/mcp/inspection_tools.cpp"],
  "Run the near-literal screen (the existing screenOriginality, default threshold 0.35) from `midigenesis_ws studio screen --json` (R6-061 conventions; no `midigenesis` alias in Round 6), MCP and GUI export; gives screenOriginality (src/analysis/analysis.cpp:623) its product caller (claims-code item 8, RP-168); reports detector name and version, threshold, compared sources with their declared provenance label (stored, not discarded), and states that it is a near-literal screen, not an overlap-risk assessment",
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
  "`midigenesis_ws studio reproduce --mgl <file> --seed <s> [--expect-sha256 <h>] --json` (R6-061 conventions) covers the MGL path: from a stored plan (including LLM-written plans such as the MG-286 accepted MGL files) re-realise and compare SMF sha256 with the recorded output; the legacy `midigenesis reproduce generation_settings.json` keeps working unchanged and gains no MGL input (no `midigenesis` alias in Round 6; MGL replay is a studio command only); `plan.replay` MCP tool (read-only)",
  ["cli.r6_studio_reproduce_mgl", "mcp.r6_plan_replay"],
  "Re-realising stored MGL plans reproduces recorded SMF hashes on the same build; mismatches are listed per track",
  ["cli.r6_studio_reproduce_mgl report"],
  "Behaviour: the deterministic path from a recorded plan is re-executable (C20-R4).",
  "Any stored offline plan fails to reproduce on the build that recorded it.",
  "R6-004 MGL songs and stored plans in workspace fixtures.",
  [("Different build?", "Report build mismatch from R6-003 provenance; compare anyway and label."),
   ("Scope of `recorded`?", "Plan text and output hashes; transcripts stay opt-in and are not needed.")],
  "mg_core replay API (new file src/mgl/replay.cpp, Qt-free, no I/O beyond the caller's buffers) used by the studio handler src/cli/studio_reproduce.cpp registered in the R6-061 command table; the legacy reproduce command in src/cli/main.cpp is not changed. Tests re-realise the R6-004 MGL songs and stored workspace plans twice and compare SMF sha256 per track.")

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
  "mg_core only (Qt-free): the conflict diagnostic, Chebyshev scalariser, weight sweep and unknown policy live in src/analysis/ranking.cpp behind ranking.h, and every existing ranker calls the one unknown-policy function. Core tests use synthetic pools with known tau, front size and missingness; no CLI or Qt change here.")

F(11, "Lab command surface for library-only capabilities", "B", [R + "001", R + "061", R + "010", R + "016", R + "018", R + "019", R + "145"], "T2", "build", "offline",
  ["C14-R3"], [],
  ["src/cli/studio_lab.cpp", "src/evolution/lab.cpp"],
  "`midigenesis_ws studio lab <capability> --json` subcommands (R6-061 conventions; no `midigenesis` alias in Round 6) for capabilities without a studio command: critic ablation, critique loop (the durable loop is also reachable through the offline full-song compose route since Round 5, c6c4fc05; this command exposes its ablation settings; including the MG-281 A1 refinement used by the MG-286 A4 arm), QD search, retry runner, the MG-286 offline arms as `studio lab arm --arm A0|A1|A2|A3 --prompt <text> --seed N` through the existing bench::generateArm (include/midigenesis/evolution/comparative_benchmark.h, today reachable only from tests/tools/real_validation.cpp; A0 prompt compiler -> algorithmic planner -> composeSong through ai::compilePrompt and ai::planFromConstraints in include/midigenesis/ai/ai.h; A2 the same plan through the MGL migration and compiler; A3 a direct preset request; A1 A2 plus the MG-281 refinement), and the two parser-only stand-ins of the X8 study (docs/lab/paper/exp/x8-results.md) as `--arm P-text` (the prompt text alone, as `midigenesis generate --prompt TEXT --seed S`) and `--arm P-hint` (adds the prompt's tempo hint and, when the genre hint names a preset, `--preset`), printing the compiled ConstraintSet (including the parsed genre) and the realised SMF sha256; each prints a manifest; documented as research commands; plus three experiment capabilities found by RP-169 (U2-U4): `studio lab plant --transform T --level L --seed N --song F` (planted-transform generation through the one planted-fixture generator of R6-018 and R6-145; result {out, labels[{type,track,bar,beat}]}; used by E04, E32, E43, E47, E51), `studio lab detect --detector motif|development --revision R` (the within-song motif finder of R6-019 and the development detector of R6-016; result {matches[{track,bar,span,score}], threshold}; E04, E31) and `studio lab rank --pool DIR --ranker pareto|composite|chebyshev|sweep` (the candidate-pool rankers of R6-010; result {ranking[], missing_objectives[]}; E11), each with JSON output (R6-061 envelope) and exit codes from the one R6-061 table (0 ok, 2 usage, 3 io, 5 validation; verdicts in result.outcome)",
  ["cli.r6_studio_lab_commands", "cli.r6_studio_lab_plant_detect_rank"],
  "Each listed capability runs from the CLI with fixed seeds and produces identical output twice; `lab arm --arm A0` reproduces the midi_sha256 of the matching A0 cell of .autonomy/evidence/MG-286/real-comparative-report-20261202.json on the build that recorded it, or reports the engine drift per cell; `lab arm --arm P-text|P-hint` gives the same SMF bytes as the matching `midigenesis generate` call on the same build; `lab plant`, `lab detect` and `lab rank` give byte-identical JSON twice for a fixed seed, a planted transform is found by `lab detect` at its labelled position, and an unknown transform, detector or ranker exits 2",
  ["cli.r6_studio_lab_commands transcript"],
  "Behaviour: library-only capabilities become reachable for experiments (G2).",
  "A capability still needs a test binary to run.",
  "R6-004 fixtures.",
  [("Stable interface?", "Marked experimental in help text; not part of the user guide."),
   ("Provider calls?", "None; offline only.")],
  "Thin studio handler in mg_studio_cli (src/cli/studio_lab.cpp, collected by the studio_*.cpp glob) over a Qt-free mg_core facade (src/evolution/lab.cpp) that wraps the critic-ablation, critique-loop, QD-search and retry-runner functions and the A0-A3 arm construction the tests call today, so no test binary is needed. Tests run each subcommand twice with fixed seeds and compare the JSON byte for byte; no Qt and no provider call.")

# ---------------------------------------------------------------- C plan fields and seams
F(12, "Recurrence ceilings and guards on campaigns", "C", [R + "001"], "T7", "build", "offline",
  ["C17-R2", "C13-R3"], [],
  ["src/evolution/campaign.cpp", "src/evolution/staged_campaign.cpp", "src/evolution/melody_guards.cpp", "src/cli/main.cpp"],
  "Implement the recurrence upper bound the plan promises (alarm when exact recurrence exceeds the plan ceiling) and apply the MCP evolution guards to campaign and staged campaign; the legacy command gains `midigenesis campaign ... --guard on|off` (default on; off is the unguarded arm of E10, RP-169 U5) and its JSON reports {selected, ceiling, flagged[]} with the guard state",
  ["core.r6_recurrence_ceiling", "core.r6_campaign_guards", "cli.r6_campaign_guard_flag"],
  "A campaign that raises exact recurrence past the ceiling is flagged and not selected; guards run on all evolution paths; `--guard off` selects without the guards and says so in the JSON, `--guard on` equals the default",
  ["core test logs"],
  "Behaviour: search cannot exceed declared recurrence silently (C17-R2, C13-R3).",
  "A guarded campaign selects a candidate over the ceiling.",
  "Seeded campaigns on R6-004 songs.",
  [("Default ceiling?", "From the plan's THEME declaration; none declared means no ceiling and a note."),
   ("Guard failure action?", "Reject and record; no silent repair.")],
  "mg_core evolution (Qt-free): campaign.cpp and staged_campaign.cpp call one recurrence-ceiling check and the existing MCP evolution guards (melody_guards.cpp) on every accepted candidate. The only CLI change is the `--guard on|off` flag on the legacy campaign command in src/cli/main.cpp (mg_core only); no Qt change. Core tests run seeded campaigns that exceed the plan ceiling and check the alarm and the guard decisions.")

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
  "mg_core MGL compiler and generators (Qt-free): the compiler passes TENSION and CADENCE targets and a position-in-form cue to narrative_energy.cpp and phrase_architecture.cpp, or marks the field declared-not-realised. Historical fixture hashes are preserved or versioned explicitly. Core tests compile planted TENSION and CADENCE plans and check density, register, dynamics and phrase-end chords.")

F(14, "Seam metrics (frozen before any boundary-aware engine)", "C", [R + "001", R + "006", R + "177", R + "217"], "T7", "build", "offline",
  ["C02-R3", "C17-R3"], [],
  ["src/analysis/metric_form.cpp", "docs/lab/engineering/rounds/round6/contracts/seam-metrics.md"],
  "Add seam metrics to the registry and freeze their definitions before any engine change: pitch jump and density step across each section boundary, harmonic continuity across the boundary, and cadence-at-boundary computed on realised notes by R6-217's realised-notes cadence checker (its notes-to-chord labeller turns the bass and soprano at the phrase end into roman numerals in the R6-177 notes_only key, then theory::classifyCadence classifies them), not by any engine-side rule. Definitions follow the boundary conventions already cited for C02-R3 (closing tonic and long notes at real boundaries) and are frozen in docs/lab/engineering/rounds/round6/contracts/seam-metrics.md; this feature changes no engine. The seam metric ids and per-boundary values appear in the registry output of `midigenesis analyze --all` and of `studio analyze` (RP-169 U6; no new command). The boundary-aware engines are R6-200 (melody) and R6-201 (transitions), which may not call these metric functions",
  ["core.r6_seam_metrics", "governance.r6_seam_contract_frozen", "cli.r6_seam_metrics_in_analyze"],
  "Seam metrics computed for all boundaries of the R6-004 songs; the contract file hash is recorded before R6-200 or R6-201 start; no generator source changes in this feature",
  ["core test report", "docs/lab/engineering/rounds/round6/contracts/seam-metrics.md sha256"],
  "Behaviour: seams become measurable with definitions fixed before any engine is tuned (C02-R3, C17-R3).",
  "Seam metrics missing on any boundary, or a definition changes after an engine feature started without a deviation entry.",
  "R6-004 songs.",
  [("Why a separate feature?", "E17 measures engines against these metrics, so the metrics must be frozen first and come from the classifier, not from the engine that is built to move them."),
   ("Metric validity?", "Recorded as `unchecked` in the R6-006 MetricCard.")],
  "mg_core analysis only (Qt-free): the seam metrics are registry entries in src/analysis/metric_form.cpp that call the R6-217 realised-notes cadence checker through its header and compute pitch-jump, density-step and continuity values per boundary. The contract file is written and hashed first; a governance test fails if it changes after R6-200 or R6-201 start, and core tests compute every boundary of the R6-004 songs.")

F(15, "Parameter integrity: density, energy and integer checks", "C", [R + "001"], "T7", "build", "offline",
  ["C03-R2", "C16-R1", "C16-R3"], [],
  ["src/generators/groove_algorithms.cpp", "src/generators/percussion_composition.cpp", "src/cli/param_parse.cpp", "src/CMakeLists.txt"],
  "Reject or round-and-warn fractional values where only integers act (no silent truncation); remove the 0-0.5 drum energy dead zone or document it as a step; expose a velocity parameter; parameter changes that have no effect are reported. The new src/cli/param_parse.cpp is appended to the explicit `add_executable(midigenesis ...)` source list in src/CMakeLists.txt; `midigenesis` still links exactly mg_core",
  ["core.r6_energy_response", "cli.r6_param_integrity"],
  "Fractional input yields a warning or error, never silent truncation; energy 0.1 and 0.4 differ; tests pass",
  ["cli.r6_param_integrity transcript"],
  "Behaviour: every declared parameter value acts or is reported (C03-R2, C16).",
  "Any parameter value is silently ignored.",
  "Parameter grid on one fixture song.",
  [("Error or warning?", "Warning plus rounding, recorded in the manifest; `--strict` makes it an error."),
   ("Hash changes?", "Versioned fixture hash changes for the energy fix.")],
  "Qt-free mg_core generator fixes (energy response in percussion_composition.cpp, integer handling in groove_algorithms.cpp) plus one shared parameter parser in src/cli/param_parse.cpp used by the legacy `midigenesis` commands, which still link only mg_core. Core tests sweep the energy grid and check that 0.1 and 0.4 differ; a CLI test feeds fractional and no-effect values and checks the warning, the rounding record and `--strict`.")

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
  "mg_core analysis (Qt-free): metric_development.cpp classifies motif occurrences as exact, transposed, varied or re-rhythmed using the R6-018 planted-transform labels as test oracle. No CLI or Qt change. Core tests run the detector on R6-018 transform outputs and check type and location per planted occurrence.")

F(17, "Brief-constraint re-check gate", "C", [R + "007"], "T4", "build", "offline", ["C06-R2", "C06-R4", "C12-R4", "C01-R3"], [],
  ["src/orchestration/critique_iteration.cpp", "src/orchestration/llm_song_plan.cpp"],
  "Before committing a revision re-check every previously satisfied brief constraint (tempo, key, length, sections) with the adherence instrument; when an accepted plan's tempo or metre differs from the brief, record a visible conflict instead of replacing silently. The decision is an explicit, scriptable approval: the API field `acceptPlanValue` (CLI flag `--accept-plan-value <field>` on the studio song commands) accepts the plan value; without it the brief value is kept and the conflict is reported. The decision and its source are recorded in the revision and the run manifest",
  ["core.r6_recheck_gate", "core.r6_plan_brief_conflict", "core.r6_plan_brief_scripted_approval"],
  "A revision that breaks a satisfied constraint is refused with the field named; a plan-vs-brief tempo conflict is reported; with no approval the brief value is kept; a scripted approver in the tests (flag set) gets the plan value and the decision is recorded; no step waits for a person",
  ["core test logs"],
  "Behaviour: revisions cannot silently undo satisfied constraints (C06-R2) and plan drift is visible (C01-R3).",
  "A breaking revision commits, or a plan tempo overrides the brief without the divergence notice Round 5 added (c6c4fc05).",
  "R6-004 briefs with planted conflicts; mock provider replies.",
  [("Override?", "Only through the explicit `acceptPlanValue` field or `--accept-plan-value` flag, recorded in the revision and manifest; the documented default for experiments is no flag (brief value kept, conflict reported)."),
   ("Interactive prompt?", "None in this feature; the GUI may offer the same choice later through the same field, and tests use a scripted approver."),
   ("Provider calls?", "None in tests; mock replies.")],
  "Orchestration layer in mg_core (Qt-free): critique_iteration.cpp re-checks every previously satisfied brief constraint through the R6-007 adherence API before a commit, and llm_song_plan.cpp records plan-brief conflicts with the scriptable approval field; no new provider behaviour. Core tests use mock-scripted plans that break a satisfied constraint or change tempo and check the conflict record and the scripted approval path.")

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
  "mg_core library (Qt-free) in src/analysis/transform_suite.cpp: deterministic seeded transforms that each emit a label file of what was planted where, plus a small test tool that writes the planted sets. Core tests check determinism (byte-identical reruns) and that each label matches the transformed notes.")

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
  "mg_core analysis (Qt-free): diversity.cpp and motif_search.cpp switch from top-note to all-voice fingerprints behind one function used by motif search and near-duplicate similarity. Existing metric values change only where documented and versioned. Core tests plant inner-voice motifs from R6-018 and check they are found and that similarity uses the same fingerprints.")

F(20, "E04 detector calibration run", "D", [R + "002", R + "018", R + "019", R + "008", R + "061"], "T5", "experiment", "offline",
  ["C15-R2", "C18-R2", "C19-R2", "C14-R3"], ["E04"],
  ["tests/r6/e04/", "docs/lab/engineering/rounds/round6/results/E-04/"],
  "Run E04 through the studio CLI (R6-061): score the within-song detectors (all-voices motif finder R6-019, development detector R6-016, originality screen R6-008) against planted labels: the primary at the shipped threshold on all 24 songs, the calibrated-threshold secondary on the split frozen with E32's folds (12 calibration and 12 test songs by the same seed list); negatives are independent R6-004 songs, engine-generated songs from other generator families and the MG-286 stored MGL files. The cross-track near-duplicate guard and its comparison detectors are calibrated only in E32, never here",
  ["research.r6_e04"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-04/result.md", "manifest.json", "attempts.jsonl"],
  "See E04.", "See E04 null rule.", "R6-018 labelled set.",
  [("Threshold tuning?", "Not on the test split; one calibration/test split by song is shared with E32 and frozen before either entry runs."),
   ("Scope against E32?", "Disjoint: E04 owns within-song recurrence and screen detectors; E32 owns the album near-duplicate guard; a detector is calibrated in one entry only.")],
  "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E04`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. The detectors are the shipped R6-019, R6-016 and R6-008 code, run through studio commands on the R6-018 planted sets. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

F(21, "E05 validator error-rate study", "D", [R + "002", R + "004", R + "061"], "T5", "experiment", "offline",
  ["C05-R2", "C05-R3", "C01-R2"], ["E05"],
  ["tests/r6/e05/", "docs/lab/engineering/rounds/round6/results/E-05/"],
  "Run E05: seeded valid and invalid MGL patches with labels from construction; measure false-pass and false-reject of parse, semantic and lint checks and patch-path visibility",
  ["research.r6_e05"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-05/result.md", "manifest.json"],
  "See E05.", "See E05 null rule.", "Generated labelled patch set (frozen).",
  [("Label source?", "Construction only (seeded edits of known-valid songs).")],
  "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E05`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

# ---------------------------------------------------------------- E reproducibility and persistence
F(22, "E01 local determinism census and /fp ablation", "E", [R + "002", R + "003", R + "009", R + "061"], "T6", "experiment", "offline",
  ["C20-R1", "C03-R4", "C20-R3"], ["E01"],
  ["tests/r6/e01/", "docs/lab/engineering/rounds/round6/results/E-01/"],
  "Run E01 through the studio CLI (R6-061) on the local machine only: same-build repeat of the release configuration of the R6-230 evidence build, its core-release configuration as the second build configuration of the same toolchain (where the studio commands run through R6-061's Qt-free host `midigenesis_studio_core`, since the core presets build no midigenesis_ws), and its fp-fast-probe configuration as the /fp:fast ablation; realise the frozen census and compare SMF sha256. A second toolchain or machine arm (for example a CI run or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision)",
  ["research.r6_e01"], "Registered analysis ran; result recorded with manifest; per-build hash tables attached",
  ["docs/lab/engineering/rounds/round6/results/E-01/result.md", "hash tables per build configuration"],
  "See E01.", "See E01 null rule.", "Engine fixtures plus R6-004 MGL songs.",
  [("Second toolchain or machine?", "Not part of the pass. Pass = local census (same-build repeat and core-only build) plus the /fp ablation. A second toolchain or machine is an optional extension (not part of pass; needs a separate owner decision)."),
   ("Workflow change?", "None; no GitHub Actions job, no artefact download, no `gh` call."),
   ("Label?", "Results are labelled per build configuration and toolchain version; nothing is called cross-machine.")],
  "Experiment via the R6-002 runner with `--bin-root " + EVIDENCE_ROOT + "`: every arm uses the binaries R6-230 built once from a detached worktree (release, core-release, fp-fast-probe); nothing is built in the agent's slot for the registered run. Arm 1 and the fp-fast-probe arm call `midigenesis_ws studio`, arm 2 calls the Qt-free `midigenesis_studio_core` host of the core tree with the same command file, and the runner compares SMF sha256 per song and seed. No product source change, so mg_core stays Qt-free; the research ctest checks the hash-table schema and a planted mismatch on a dry run.")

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
  "mg_core workspace (Qt-free): archive.cpp writes an SMF per revision head and a JSON note list into the portable archive, and archive_container.cpp reads them without the project database. A cross-version archive fixture is committed under tests/fixtures/r6/archive/. Core tests open the fixture with the current build and read the data-only renders with a stdlib reader.")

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
  "Workspace service API, no new mutable store: midigenesis_ws handlers in src/cli_ws/ and the MCP song-workspace tools call the existing promote and merge service functions with the same lock, stale-revision and conflict checks as the GUI. The Qt dependency stays in the midigenesis_ws host and mg_workspace_qt; mg_core is unchanged. CLI and MCP tests script promotion and merge on fixture projects, including a stale revision and a locked region.")

F(26, "E08 kill-and-recover over real histories", "E", [R + "002", R + "025", R + "061"], "T14", "experiment", "offline",
  ["C09-R1", "C09-R2", "C07-R2"], ["E08"],
  ["tests/r6/e08/", "docs/lab/engineering/rounds/round6/results/E-08/"],
  "Run E08: kill the workspace process at random points during scripted histories and recover",
  ["research.r6_e08"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-08/result.md"],
  "See E08.", "See E08 null rule.", "Scripted histories from R6-004 songs.",
  [("Power cut?", "Not part of the pass; process kill is the registered fault. A power-cut arm is an optional extension (not part of pass; needs a separate owner decision).")],
  "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E08`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. The process-kill arm is driven by the runner, which kills the studio process at sampled commit points. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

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
  "mg_core export (Qt-free): package.cpp and smf.cpp collect every dropped item into one drop report written as a sidecar and returned to the CLI and UI. CLI tests export fixtures with tempo changes, key changes and overlaps and compare the sidecar with a golden report; the structure check runs on bundles.")

F(28, "E07 MIDI roundtrip with two comparison methods", "F", [R + "002", R + "004", R + "009", R + "027", R + "061", R + "220", R + "224"], "T8", "experiment", "offline",
  ["C08-R2", "C08-R4", "C08-R1"], ["E07"],
  ["tests/r6/e07/", "docs/lab/engineering/rounds/round6/results/E-07/"],
  "Run E07 through the studio CLI (R6-061): export, re-import (SMF only: main has no MusicXML reader, so the MusicXML note F1 secondary was dropped before the freeze; record that pre-freeze deviation in " + ENG + "/results/E-07/deviations.md citing RP-169 U1; no reader is added in Round 6), compare notes, tempo and metre maps with two in-house comparison methods; as secondary checks (the former E66), compile, decompile, compile (R6-009) and export with re-import of the accepted recorded plans read through the R6-220 loader, on the evidence build that includes the lossless decompile fix R6-224. A third-party reader arm is an optional extension (not part of pass; needs a separate owner decision for the download)",
  ["research.r6_e07"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-07/result.md"],
  "See E07.", "See E07 null rule.", "R6-004 songs and engine fixtures; accepted recorded plans via the R6-220 loader.",
  [("MusicXML re-import?", "Not measured: no MusicXML reader exists on main and Round 6 adds none; the MusicXML F1 secondary is dropped as a logged pre-freeze deviation (RP-169 U1); MusicXML export itself is still exercised."),
   ("Third-party reader?", "Not part of the pass; the two in-house methods are the registered analysis. A third-party reader is an optional extension (not part of pass; no download in Round 6).")],
  "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E07`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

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
  "Workspace service (Qt-free core part): one shared scope check in scope_check.cpp, called from the commit path in service.cpp and the merge path in selective_merge.cpp, enforces section locks from region_locks.h and declared commit scope. Core tests commit whole scores, agent proposals and selective merges that touch locked notes and check refusal and the dropped-note report.")

F(30, "Semantic merge check", "F", [R + "029", R + "177", R + "216"], "T11", "build", "offline", ["C04-R4", "C07-R1"], [],
  ["src/workspace/merge_conflicts.cpp", "src/workspace/selective_merge.cpp"],
  "Extend the existing conflict report of src/workspace/merge_conflicts.cpp (and its use in src/workspace/selective_merge.cpp) so that, beyond spatial overlap, it flags merges that create register collisions, parallel fifths or octaves between merged parts (from R6-216's located voice-leading checkers, which reuse metric_voice.cpp; no third implementation) or chord-fit drops. Advisory: a flagged merge commits only with the explicit, scriptable approval `acceptSemantic` (CLI flag `--accept-semantic` on `studio branch merge`), recorded in the revision; without it the merge is held and reported",
  ["core.r6_semantic_merge", "core.r6_semantic_merge_scripted_approval"],
  "Planted semantic clashes flagged; clean merges pass; a flagged merge without approval commits nothing; a scripted approver in the tests commits it and the approval is recorded; no step waits for a person",
  ["core test report"],
  "Behaviour: merges report musical clashes (C04-R4).",
  "Planted clash not flagged.",
  "Planted merge fixtures.",
  [("Blocking?", "Advisory, but a flagged merge needs the explicit `acceptSemantic` / `--accept-semantic` approval; experiments state the flag in their manifest (documented default: not set, merge held and counted)."),
   ("Parallel-fifth logic?", "Calls R6-216's located checkers (which reuse metric_voice.cpp); no new voice-leading code here.")],
  "Workspace service (Qt-free, mg_core side of src/workspace) extending merge_conflicts.cpp and selective_merge.cpp: the conflict report gains semantic entries from the R6-216 checkers run on the merged candidate, and the merge holds unless `acceptSemantic` is set. Core tests plant register collisions, parallel fifths and chord-fit drops in merge fixtures and use a scripted approver; no Qt or GUI change.")

F(31, "E06 X4b edit-contract experiment", "F", [R + "002", R + "029", R + "030", R + "061"], "T11", "experiment", "offline",
  ["C07-R1", "C04-R4"], ["E06"],
  ["tests/r6/e06/", "docs/lab/engineering/rounds/round6/results/E-06/"],
  "Run E06: adjacent (lock-touching) proposals from several principals as the primary population (false refusals of proposals that change no locked note), disjoint proposals as a check (any false refusal fails it) and overlapping proposals; count false refusals and lost accepted changes",
  ["research.r6_e06"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-06/result.md"], "See E06.", "See E06 null rule.", "Scripted proposals on R6-004 songs.",
  [("Principals?", "Scripted CLI and MCP clients; no providers.")], "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E06`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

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
  "src/ai (Qt-free) decorator over the existing ScriptedModelProvider (symbol in include/midigenesis/ai/provider.h) plus provider-factory registration; no new replay or scripted-reply logic. Faults come from a declared schedule file and isMock() stays true at 0 USD. Core tests run each fault class on a fixed schedule and check the provider error, latency and cost records.")

F(33, "E14 mocked provider fault grid", "G", [R + "002", R + "032", R + "061"], "T9", "experiment", "offline",
  ["C12-R3", "C11-R4"], ["E14"],
  ["tests/r6/e14/", "docs/lab/engineering/rounds/round6/results/E-14/"],
  "Run E14: fault types (timeout, 429, 5xx, malformed, refusal, truncated stream, uncertain delivery) x retry policy on the mock provider",
  ["research.r6_e14"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-14/result.md"], "See E14.", "See E14 null rule.", "Mock fault scripts.",
  [("Real providers?", "No; the grid is mock only.")], "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E14`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

F(36, "Seeded-fault song set and answer key", "G", [R + "018"], "T4", "research-only", "offline", ["C05-R1", "C06-R1"], [],
  ["tests/r6/faults/"],
  "A frozen set of songs with seeded musical faults (wrong chord tones, register collisions, broken section counts, tempo drift, recurrence over the ceiling), each with a labelled answer key (fault class, track, section, bar range), made with the R6-018 planting library and its label schema, plus a sha256 manifest; consumed by the R6-094 fault locator and the critique counterfactual harness. The former diagnosis arms (no tools, precomputed facts, tool calls on the mock) are removed with E20: no recorded responses exist for them",
  ["governance.r6_fault_set_manifest"],
  "Every fault song validates, its answer key matches the planted edit recorded by R6-018, and the manifest hashes match; tests named here pass",
  ["tests/r6/faults/manifest.json", "tests/r6/faults/answer-key.json"],
  "Behaviour: fault locators and critique checks are scored on one labelled fault set (C05-R1, C06-R1).",
  "A fault song differs from its recorded planting, or a label disagrees with the planted edit.",
  "R6-018 planted transforms on R6-004 songs.",
  [("Fault classes?", "Frozen in tests/r6/faults/README.md before any consumer runs; classes are additions to R6-018's library, never a second planting generator."),
   ("Diagnosis arms?", "Removed (E20 cut): a mock cannot speak to diagnosis and no recorded responses exist.")],
  "Data and a generator script only: the R6-018 planting library writes the fault songs and answer key under tests/r6/faults/ with `python -I`; no C++ or CMake change, so the Qt-free core is untouched. The governance check recomputes every sha256 and replays each planting from its recorded seed.")

F(37, "Located repair and resample strategies for the loop", "G", [R + "017"], "T4", "build", "offline",
  ["C06-R1", "C06-R3", "C06-R4", "C02-R4"], [],
  ["src/orchestration/revision_arms.cpp"],
  "Two revision strategies at matched budget with a configurable round limit, used by the R6-091 loop and compared in E29 (E21 is merged there as ablation R): located repair (re-realise only the located track, section or bar range with a new seed and re-check) and resample (re-realise the whole song with a new seed); per-round constraint satisfaction is recorded. Self-critique is removed with E21: without a model it has no content",
  ["core.r6_revision_arms"],
  "Both strategies run at the same evaluation budget on scripted failed-constraint cases and record per-round curves; located repair changes nothing outside the located span (hash check); tests named here pass",
  ["core test logs"], "Behaviour: the E29 loop can compare located repair with resampling at matched compute (C06-R1, C06-R3).", "Strategies not budget-matched, or located repair changes material outside its span.",
  "R6-004 songs with planted failed constraints.", [("Round limit?", "1..8, recorded; the loop's stop rules decide."), ("Provider?", "None: offline engines only.")],
  "Orchestration in mg_core (Qt-free): revision_arms.cpp implements located repair and resample at a matched evaluation budget with a configurable round limit, re-checking through R6-017. Core tests run both strategies on planted failed-constraint cases and check budgets, locality and the per-round records.")

# ---------------------------------------------------------------- H telemetry and privacy
F(43, "Audit telemetry fields and audit export", "H", [R + "001", R + "061"], "T9", "build", "offline", ["C11-R3", "C11-R4"], [],
  ["src/ai/audit.cpp", "include/midigenesis/ai/audit.h", "src/cli/studio_audit.cpp"],
  "Main already records per-call latency and the raw stop reason (audit format v2, merge 791e516d) and cache creation and read tokens (src/ai/audit.cpp); this feature adds only what is still missing: runtime, weight format and quantisation for local models, and an export of the audit as redacted JSON lines with a per-configuration summary table, reachable as `studio audit export --out F` (RP-169 U7; result {calls[{provider,class,stop_reason,tokens,usd,millis}]}, content-free and sorted; JSON output (R6-061 envelope) and exit codes from the one R6-061 table (0 ok, 2 usage, 3 io; verdicts in result.outcome))",
  ["core.r6_audit_fields", "cli.r6_audit_export"],
  "New fields present for mock calls; export contains no prompt text or credentials; `studio audit export` gives byte-identical output twice and exits 3 on an unwritable path",
  ["export goldens"], "Behaviour: telemetry needed by E13 exists (C11-R3).",
  "Any field missing or export leaks content.", "Mock calls.",
  [("Content in export?", "Never; counts and codes only.")], "src/ai, Qt-free part: audit.cpp and audit.h keep the format v2 fields from 791e516d unchanged and add runtime, weight format and quantisation fields and a redacted JSON-lines export with a per-configuration summary. Core tests write audits from mock calls and check every field and the redaction; a CLI test checks the export.")

F(44, "Pinned model id in audit and run records", "H", [R + "001"], "T9", "build", "offline", ["C11-R2"], [],
  ["src/ai/claude_connect.cpp", "src/ai/model_parameters.cpp"],
  "Pinning an exact Claude model id is merged on main (selectPinnedModel and ClaudeConnector::setPinnedModel in src/ai/claude_connect.cpp, commits 46b50a0f and dde52f17), so this feature only closes what remains: the pinned id, the pinned/newest selection reason and any capability probe result are written into every audit record and into the run records the studio CLI emits, and a test proves no call uses another model when a newer one is listed; when no pin is set the default (newest Opus, src/ai/claude_connect.cpp:229-243) is announced before the first call ('model not pinned; using <id>') and recorded as `selection: newest` (claims-code item 3, RP-168)",
  ["core.r6_pin_model"],
  "Pinned id used for every call; no silent change when a newer model appears; an unpinned run prints the announcement and records `selection: newest`",
  ["core test logs"], "Behaviour: runs are tied to a model version (C11-R2).",
  "A pinned run uses another model.", "Mock model list.",
  [("Default?", "Newest Opus stays the default for normal use (owner MG-587)."), ("Pinning itself?", "Already merged on main; not rebuilt here.")], "src/ai (Qt-free): claude_connect.cpp and model_parameters.cpp keep the merged pinning and add the record fields for the pinned id, selection reason and capability-probe result. Tests use the mock provider and fixture configurations; no outbound connection.")

F(45, "Requested-form completion check, cap-hit counters and retry alignment", "H", [R + "007"], "T9", "build", "offline",
  ["C12-R1", "C12-R2", "C12-R3", "C12-R4"], [],
  ["src/ai/budget.cpp", "src/workspace/retry_policy.cpp"],
  "Count cap hits per call class; check a whole multi-call plan against the role's share up front; after a normally ended plan compare delivered sections, length and tempo with the brief. Retry alignment is already merged on main (merge dde52f17: 5xx and timeouts are held for the person, automatic resend only for rate limits, src/workspace/retry_policy.cpp), so this feature adds a regression test for it and no retry change",
  ["core.r6_cap_hits", "core.r6_plan_budget_precheck", "core.r6_requested_form"],
  "Counters increment on mock cap hits; precheck refuses an over-share plan; incomplete form flagged",
  ["core test logs"], "Behaviour: budget behaviour is measurable (C12).", "Any counter or check missing.",
  "Mock replies.", [("Auto-resend?", "Never for uncertain requests; unchanged.")], "src/ai and workspace (Qt-free): budget.cpp counts cap hits per call class and prechecks a multi-call plan against the role share; retry_policy.cpp is unchanged (the merged no-resend policy of dde52f17 gets a regression test); a requested-form check compares delivered sections, length and tempo with the brief. Core tests use mock-scripted calls that hit caps, return 5xx and under-deliver.")

F(46, "E13 telemetry and stored-attempt mining", "H", [R + "002", R + "043", R + "061", R + "220"], "T9", "experiment", "offline",
  ["C12-R1", "C12-R3", "C11-R4", "C11-R3"], ["E13"], ["tests/r6/e13/", "docs/lab/engineering/rounds/round6/results/E-13/"],
  "Run E13 on the recorded calls (0 USD, no provider contacted), reading every record only through the R6-220 recorded-plan corpus loader (scripts/experiments/corpus.py), so every entry sees one deduplicated record set; the record count per source is reported and must equal the loader's source census; counts and proportions without intervals (census)", ["research.r6_e13", "research.r6_e13_loader_parity"],
  "Registered analysis ran; result recorded with manifest; the per-source record counts equal the R6-220 source census", ["docs/lab/engineering/rounds/round6/results/E-13/result.md"],
  "See E13.", "See E13 null rule.", "MG-286 cells and wire logs and MG-642 stage records, read through the R6-220 corpus loader.",
  [("Raw transcripts?", "Not used; counts only."),
   ("Own parser?", "No: E13 reads the recorded records only through the one R6-220 loader; a test fails if E13 code opens an evidence file directly."), ("Repair funnel?", "E58 part 3 owns it; E13 does not repeat it.")],
  "Experiment via the R6-002 runner: a stdlib analysis script (`python -I`) iterates the records yielded by the R6-220 corpus loader, classifies cap hits, refusals, malformed replies and stop reasons per provider and call class, and writes counts and proportions. No C++ change and no Qt; tests run the script on a small fixture copied from the cell schema and compare its counts with the loader's census.")

F(47, "Tool-result redaction and loopback-bind check", "H", [R + "001"], "T10", "build", "offline",
  ["C10-R2", "C10-R1", "C10-R3"], [],
  ["src/ai/privacy.cpp", "src/ai/connection_status.cpp", "src/ai/consent_policy.cpp"],
  "Apply redaction and the turn cap to tool-result text; warn when a local model server listens on a non-loopback address, and make src/ai/consent_policy.cpp check the resolved bind address instead of trusting the profile kind (claims-code item 9, RP-168); audit allowlisted and user-added hosts for relay endpoints",
  ["core.r6_tool_result_redaction", "core.r6_loopback_bind_check"],
  "Planted secrets in tool results are redacted; non-loopback bind raises a warning",
  ["core test logs"], "Behaviour: tool results follow the same privacy path (C10-R2).",
  "A planted secret reaches a payload.", "Planted tool results.",
  [("Block or warn on bind?", "Warn and require consent; no silent connect.")], "src/ai (Qt-free): privacy.cpp applies the existing redaction and turn cap to tool-result text, and connection_status.cpp warns on a non-loopback local-model bind and audits allowlisted hosts. Core tests plant secrets in tool results and a non-loopback bind fixture; no outbound connection.")

F(48, "E15 canary egress test", "H", [R + "002", R + "032", R + "047", R + "061"], "T10", "experiment", "offline",
  ["C10-R1", "C10-R3", "C10-R4"], ["E15"], ["tests/r6/e15/", "docs/lab/engineering/rounds/round6/results/E-15/"],
  "Run E15 through the studio CLI (R6-061): offline runs with canaries, and mock-provider runs on the in-process deterministic mock (R6-032), since the studio CLI is Qt- and network-free and cannot reach a loopback server. Primary: absence of any endpoint, checked out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` (and UDP endpoints with `Get-NetUDPEndpoint`) for every studio CLI process at a fixed interval and records every endpoint, loopback included; the in-process network counters (MG-292) are a secondary check. Polling can miss very short-lived connections; the interval and this limit are stated in the result. An OS packet capture arm is an optional extension (not part of pass; needs a separate owner decision)",
  ["research.r6_e15"], "Registered analysis ran; result recorded with manifest", ["docs/lab/engineering/rounds/round6/results/E-15/result.md"],
  "See E15.", "See E15 null rule.", "R6-004 briefs with canary strings.",
  [("Packet capture?", "Not part of the pass; the registered result uses out-of-process endpoint polling (any endpoint counts) with the in-process R6-032 mock, and in-process counters as secondary. An OS packet capture (pktmon) is an optional extension (not part of pass)."),
   ("Polling interval?", "100 ms, frozen in E15; the result states that connections shorter than the interval may be missed.")],
  "Experiment via the R6-002 runner calling only the studio CLI; a stdlib poller started by the runner samples the endpoint tables of every studio CLI child process every 100 ms and writes them to the attempt log. Nothing in mg_core changes and nothing links Qt; the governance test plants a fixture process that opens a loopback socket and checks the poller reports it.")

# ---------------------------------------------------------------- I metric and selection honesty
F(49, "Human-referenced bands and style-band diagnosis", "I", [R + "006"], "T12", "build", "offline",
  ["C15-R1", "C16-R2", "C16-R4", "C13-R2", "C15-R3"], [],
  ["src/analysis/metric_style.cpp", "src/orchestration/genre_specialist.cpp"],
  "Store human-reference statistics as bands for matching metrics only, from a fixed, pre-listed reference set: the links already verified in docs/lab/paper/evidence/literature/C13.json, C15.json and C16.json whose numbers are already quoted there (copied into docs/lab/engineering/rounds/round6/style-bands-sources.json in the feature's first commit with the link key, quote and page or table); no new literature search, download or reading. A band is created only where the source's measure name maps to a registry metric through a fixed mapping table frozen in the same file; every other source is listed as `literature-only, not transcribed`. Diagnose a song against bands; treat genre ranges as soft everywhere (genre specialist included); label loop-vs-form discrimination as unvalidated",
  ["core.r6_style_bands", "core.r6_genre_soft_ranges", "governance.r6_style_band_sources"],
  "Every band cites a pre-listed source and its measure; a band from a source outside the frozen list or with an unmapped measure is refused; genre specialist no longer treats ranges as hard",
  ["docs/lab/engineering/rounds/round6/style-bands.md"], "Behaviour: references are explicit and matched (C15-R1, C16-R4).",
  "A band without citation or with a mismatched measure is used.", "Published statistics only; no corpora copied.",
  [("Downloads or new searches?", "None; only numbers already quoted in the verified docs/lab/paper/evidence/literature records are used."),
   ("Measure matching?", "By the frozen mapping table only; no judgement call during implementation; unmapped sources stay `literature-only, not transcribed`.")], "mg_core analysis and orchestration (Qt-free): metric_style.cpp stores reference bands only for metrics whose definition matches the source, read from docs/lab/engineering/rounds/round6/style-bands-sources.json, and genre_specialist.cpp uses them as soft ranges. Core tests check refused mismatched measures and band lookups; the governance test checks every band against the pre-listed source numbers.")

F(50, "E09 seed variance", "I", [R + "002", R + "005", R + "061"], "T12", "experiment", "offline",
  ["C13-R4", "C13-R1"], ["E09"], ["tests/r6/e09/", "docs/lab/engineering/rounds/round6/results/E-09/"],
  "Run E09", ["research.r6_e09"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-09/result.md"], "See E09.", "See E09 null rule.", "R6-004 briefs.",
  [("Seeds?", "20 per brief from the 20261203 family.")], "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E09`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

F(51, "E10 composite exploitation probe", "I", [R + "002", R + "012", R + "007", R + "061"], "T12", "experiment", "offline",
  ["C13-R3"], ["E10"], ["tests/r6/e10/", "docs/lab/engineering/rounds/round6/results/E-10/"],
  "Run E10", ["research.r6_e10"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-10/result.md"], "See E10.", "See E10 null rule.", "R6-004 songs.",
  [("Campaign size?", "Fixed in E10.")], "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E10`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

F(52, "E11 X7b selection comparison and missingness audit", "I", [R + "002", R + "010", R + "007", R + "061"], "T12", "experiment", "offline",
  ["C14-R1", "C14-R2", "C14-R4"], ["E11"], ["tests/r6/e11/", "docs/lab/engineering/rounds/round6/results/E-11/"],
  "Run E11", ["research.r6_e11"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-11/result.md"], "See E11.", "See E11 null rule.", "Candidate pools from R6-004 briefs.",
  [("Pool size?", "Fixed in E11.")], "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E11`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

# ---------------------------------------------------------------- J ablation and album
F(53, "E02 plan ablation suite: brief-level adherence and off-target effects", "J", [R + "002", R + "007", R + "009", R + "011", R + "061", R + "220"], "T3", "experiment", "offline",
  ["C02-R1", "C17-R1", "C15-R4", "C15-R3", "C20-R4"], ["E02"], ["tests/r6/e02/", "scripts/experiments/e02/analysis.py", "docs/lab/engineering/rounds/round6/results/E-02/"],
  "Run E02 through the studio CLI (R6-061: `studio reproduce` R6-009, `studio adherence` R6-007, `studio analyze`): full plan vs flat (primary), THEME stripped and REGISTER off (FOLLOW HARMONY is in 0 of 183 recorded plans and the engine-dependency ablation would need an engine change, so neither is run), on three input strata that are never pooled: the R6-004 songs and briefs (primary; their briefs state section count and order; LLM-written, by a Claude Code agent session), the accepted Claude-written MG-286 plans and the accepted Qwen plans (scored against the frozen R6-220 attribute sidecar of their tuning prompts, which state no sections). Primary: brief-level form adherence of the realised song (segment count and order against the brief's section targets, on a notes-only segmentation of the realised notes by the frozen stdlib script scripts/experiments/e02/analysis.py, which ignores the plan's SECTION statements and tags), full minus flat; the flat plan's declared section count is by_construction; realised key (KeyEvidence::NotesOnly) is an off-target equivalence secondary (TOST, margin 0.05); tempo and metre are by_construction checks; other off-target effects (fields the element does not control) by equivalence test; the element-specific drop is a by_construction manipulation check reported as a check. This folds in the former E16 (recorded-plan perturbation); the plan files are read through the R6-220 loader with mgl_sha256 verified",
  ["research.r6_e02"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-02/result.md", "docs/lab/engineering/rounds/round6/results/E-02/ablations-manifest.json"],
  "H1: flattening the section plan lowers brief-level form adherence of the realised R6-004 songs (one-sided Wilcoxon, raw p adjusted once in R6-090 within family C02-R1); off-target effects, realised key included, stay within the 0.05 equivalence margin. Falsifier: the flat ablation does not lower form adherence while the manipulation checks pass.",
  "Null: the elements change their own declared fields (by construction) with no distinguishable effect on the realised form against the brief at the stated MDE; reported as such, never as 'elements do not matter'.",
  "MG-286 accepted MGL files (Claude and Qwen, via the R6-220 loader with mgl_sha256 checked), the R6-220 prompt attribute sidecar, R6-004 MGL songs and briefs; no provider call.",
  [("Ablation by edit?", "Mechanical MGL rewrites, frozen as files with a sha256 manifest before the run."),
   ("Element absent from a recorded plan?", "Not ablatable in that plan; counted and listed; n per element stated (E58 reports construct usage)."),
   ("Why is the element-specific drop not the primary?", "The declared section count is guaranteed by the compiler semantics (by_construction); the primary scores the realised song against the brief's section targets, and the off-target secondaries ask what else changes.")], "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E02`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

F(54, "E03 X3b parameter adherence", "J", [R + "002", R + "015", R + "013", R + "061"], "T7", "experiment", "offline",
  ["C03-R2", "C16-R1", "C16-R3", "C17-R4"], ["E03"], ["tests/r6/e03/", "docs/lab/engineering/rounds/round6/results/E-03/"],
  "Run E03", ["research.r6_e03"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-03/result.md"], "See E03.", "See E03 null rule.", "Parameter grid on R6-004 songs.",
  [("Grid?", "Fixed in E03.")], "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E03`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

F(55, "E17 seam baseline", "J", [R + "002", R + "014", R + "177", R + "217", R + "200", R + "201", R + "061"], "T7", "experiment", "offline",
  ["C02-R3", "C17-R3"], ["E17"], ["tests/r6/e17/", "docs/lab/engineering/rounds/round6/results/E-17/"],
  "Run E17 through the studio CLI (R6-061): current engines vs the boundary-aware engines (R6-200 melody, R6-201 transitions) scored with the seam metrics frozen by R6-014 before either engine feature started; the primary is the held-out cadence-at-boundary rate from R6-217's realised-notes cadence checker (key from R6-177 notes_only)", ["research.r6_e17"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-17/result.md"], "See E17.", "See E17 null rule.", "R6-004 songs.",
  [("Metric validity?", "Seam metrics stay diagnostics.")], "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E17`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. The engines' modes are switched by studio flags; the held-out seam metrics come from R6-014 and R6-217. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

F(56, "Album checks: palette, signature, arc baseline and order profiles", "J", [R + "019"], "T13", "build", "offline",
  ["C18-R1", "C18-R3", "C18-R4"], [],
  ["src/composer/album.cpp", "src/composer/album_metrics.cpp", "src/workspace/album_store.cpp"],
  "Check the declared album palette and harmonic signature on realised tracks (today album.cpp:266-284 only validates and stores them and album_metrics.cpp never reads them; claims-code item 1, RP-168); arc check reports a shuffled-order baseline distribution; more than one arc template (album.cpp:254 accepts only `classic-v1`) and order profiles selectable (not one hard-coded arc); cross-track duplication screen with a stated threshold",
  ["core.r6_album_palette", "core.r6_album_arc_shuffle", "core.r6_album_dup_screen"],
  "Palette violations flagged; arc report shows observed vs shuffle percentile; duplication threshold reported",
  ["core test logs"], "Behaviour: album constraints are checked, not only declared (C18).",
  "A declared album constraint is never checked.", "Album fixtures from R6-004 songs.",
  [("Default arc?", "None preselected: the profile is an explicit parameter (`orderProfile` in the API, `--order-profile <name>` on the studio album commands), recorded in the album and the manifest; with no profile the arc check reports `no profile chosen` and runs no arc test. Experiments name the profile in their entry; tests use a scripted choice."),
   ("Duplication screen?", "Queries the all-voices fingerprints of R6-019; no separate fingerprint code.")],
  "Qt-free mg_core composer and workspace code: palette and harmonic-signature checks and the arc check with selectable order profiles in src/composer/album_metrics.cpp, the profile choice persisted through src/workspace/album_store.cpp, and the duplication screen as a query of the R6-019 fingerprints. Core tests use R6-004 album fixtures with planted palette violations, known best and worst orders and near-duplicate pairs; the studio arc command is R6-057.")

F(57, "Album arc check command and order-profile catalogue", "J", [R + "056", R + "061"], "T13", "build", "offline",
  ["C18-R1", "C18-R3"], [],
  ["src/cli/studio_album_arc.cpp", "docs/lab/engineering/rounds/round6/contracts/order-profiles.md", "tests/r6/album_arc/"],
  "Build part of the former E12 feature (E12 is removed; E31 owns the shared-bible vs independent-songs contrast): ship `midigenesis_ws studio album arc --album <id> --order-profile <name> --json` (R6-061 conventions, handler collected by the studio_*.cpp glob) that scores a chosen track order under a named order profile and reports its percentile among all orders of the same tracks (exhaustive up to 8 tracks, 720 orders for six; a seeded sample of 10,000 orders above 8), using the R6-056 arc check and profiles; and freeze the order-profile catalogue (`classic-v1` and any other profile with its scoring rule) in docs/lab/engineering/rounds/round6/contracts/order-profiles.md before any album experiment runs. No experiment is analysed here",
  ["cli.r6_studio_album_arc", "governance.r6_order_profiles_frozen"],
  "The command reports observed score, percentile and the number of orders compared for fixture albums with known best and worst orders; without `--order-profile` it reports `no profile chosen` with exit 0 and runs no arc test; the catalogue hash is recorded and a governance check fails if it changes after a registered run; output is byte-identical on rerun",
  ["cli.r6_studio_album_arc golden JSON", "docs/lab/engineering/rounds/round6/contracts/order-profiles.md sha256"],
  "Behaviour: an album order is scored against every alternative order under an explicitly named profile, scriptable from the studio CLI (C18-R1, C18-R3); E31 uses it for its order-percentile secondaries.",
  "An arc result is reported without a named profile, the percentile ignores some orders, or the catalogue changes after a registered run without a deviation entry.",
  "Album fixtures from R6-004 songs with planted best and worst orders.",
  [("LLM?", "None; offline engines only."),
   ("Relation to E31?", "E31 (R6-104) owns the album-loop question and the B-vs-C contrast; it calls this command for the percentile of the chosen order (arm A) and of arm B's classic-v1 order. This feature runs no experiment."),
   ("Order profile?", "Explicit parameter, no default; `classic-v1` is defined in the frozen catalogue.")],
  "Thin studio handler in mg_studio_cli (src/cli/studio_album_arc.cpp) over the Qt-free R6-056 arc check and profile functions in mg_core (src/composer/album_metrics.cpp); no new scoring code and no Qt. Order enumeration is exhaustive up to 8 tracks and a seeded sample above. Tests use fixture albums with planted best and worst orders, check the no-profile path and compare the JSON of two runs byte for byte.")

# ---------------------------------------------------------------- K integration
F(58, "Evidence bridge to the paper", "K", [R + "002"], "T1", "research-only", "offline", ["C20-R3"], [],
  ["docs/lab/engineering/rounds/round6/results/README.md", "scripts/experiments/evidence.py"],
  "A results registry listing every E-NN with outcome, primary estimate, interval, MDE, manifest hash and the claim/reason it informs, for the research lead; null and contrary results listed like supporting ones",
  ["governance.r6_results_registry"],
  "Registry lists every E-NN entry with its weight (contrast, census, by_construction), family and status (not run / not estimable / run) and validates against result files; it renders the paper tables from result files only",
  ["docs/lab/engineering/rounds/round6/results/registry.json"], "Behaviour: results flow to the paper without selection.",
  "An entry with a run result is missing or its outcome differs from the result file.",
  "Result files.", [("Who edits the paper?", "Only the research lead.")], "Research-only Python (`python -I`, standard library): scripts/experiments/evidence.py reads docs/lab/engineering/rounds/round6/results/E-NN/ result and manifest files and writes the registry table; no C++ or CMake, so the Qt-free core is untouched. The governance test runs it on synthetic results with support, null, contrary and not_estimable outcomes and checks every one is listed.")

F(59, "Round 6 scripted journeys", "K", [R + "007", R + "008", R + "025"], "T1", "build", "offline", [], [],
  ["tests/journeys/r6/"],
  "End-to-end CLI and MCP journeys: brief to plan to song, adherence, screen, reproduce, export report, promote; offline",
  ["cli.r6_journeys"], "All journeys pass offline with zero outbound connections",
  ["journey transcripts"], "Behaviour: instruments work together.", "Any journey fails.",
  "R6-004 briefs.", [("GUI?", "Not in scripted journeys; covered by existing UX tests.")], "Tests only: CLI and MCP journey scripts under tests/journeys/r6/ drive midigenesis_ws studio commands and MCP tools offline from brief to promote. No product code change, so mg_core stays Qt-free. Each journey compares its JSON outputs with goldens and checks zero outbound connections.")

# Predecessors of R6-060 are computed by build_proposal.finalize_integration over ALL features (base and blocks): every
# feature except R6-001 and except any feature that is itself a descendant of R6-060. The list below is a placeholder.
F(60, "Round 6 integration and reconciliation", "K",
  [R + "002"], "T1", "build", "offline", [], [],
  [ENG + "/", ".autonomy/"],
  "Lead feature (exempt from P2's ban on writes to shared state: it writes .autonomy/ledger.json, the evidence index and the owner review by design). Full gate, evidence index, owner review file, reconciliation of every Round 6 record and the Round 6 evidence release: every paper reason mapped to its experiment result by the backing rule of round6-plan.md, word for word: " + BACKING_RULE + ". Census, check, by_construction and reanalysis results are checks or descriptions, and a shipped instrument alone backs nothing; " + HOLM_ROUND + ". Results are rendered into the paper tables by R6-082; every experiment ran on its offline or recorded-data arms; optional extensions (outside the batches) are listed as not run",
  ["governance.", "docs."], "Full gate green; every Round 6 record passed or not_applicable with reason; no record blocked; every experiment has a result file with outcome",
  ["docs/lab/engineering/rounds/round6/final-reconciliation.md"], "Behaviour: the round closes honestly.",
  "A record is marked passed without its evidence.", "-",
  [("Optional extensions?", "Listed as not run; they are outside the Round 6 pass and never block a record.")], "Lead feature, run by the lead (exempt from the P2 shared-state ban): the lead runs the full gate, builds the evidence index and owner-review file and reconciles every Round 6 record with `python -I` scripts. No product code change, so the Qt-free core boundary is unchanged. The governance and docs checks (including owner_review freshness) are the tests.")

# ---------------------------------------------------------------- review follow-up (new ids R6-198..R6-201)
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
  "Thin surfaces over the R6-006 MetricCard: an mg_studio_cli handler (Qt-free) for `studio metrics card`, the mg_mcp catalog (links mg_core only) and Qt only for the GUI tooltip in compare_metrics_panel.cpp. CLI and MCP tests compare card JSON with the registry; a UX test checks the tooltip text and its screen-reader name.")

F(200, "Boundary-aware melody engine", "C", [R + "013", R + "014", R + "009"], "T7", "build", "offline", ["C02-R3", "C17-R3"], [],
  ["src/generators/melody.cpp", "src/cli/mgl_cli.cpp"],
  "The melody (lead) engine family uses the R6-013 position-in-form cue to place closing tones and longer final notes at section ends, as an opt-in, deterministic mode selected by `--engine-mode default|boundary-aware` on `studio reproduce` (R6-009) and `midigenesis mgl compile` (RP-169 U6; R6-201 adds the transition family to the same flag); it may not call the R6-014 seam metric functions or the cadence classifier (held-out measures for E17)",
  ["core.r6_boundary_melody", "governance.r6_boundary_engine_heldout", "cli.r6_engine_mode_flag"],
  "Mode is opt-in and deterministic per seed; songs with the mode off keep their hashes; a governance check finds no call from src/generators to the seam metric or cadence classifier functions",
  ["core test report"],
  "Behaviour: the melody engine can respond to section boundaries without seeing the measures that judge it (C02-R3, C17-R3).",
  "The mode changes output when off, or the engine reads a held-out measure.",
  "R6-004 songs.",
  [("Default on?", "Opt-in until E17 reports."),
   ("One family only?", "Yes; the transition family is a separate feature.")],
  "mg_core generators (Qt-free): melody.cpp gains an opt-in boundary mode driven by the R6-013 position-in-form cue; historical fixture hashes are preserved when the mode is off. A governance test fails if the engine calls the seam metrics or the R6-217 cadence checker; core tests check deterministic output and closing tones at section ends.")

F(201, "Boundary-aware transition engine", "C", [R + "013", R + "014", R + "200"], "T7", "build", "offline", ["C02-R3", "C17-R3"], [],
  ["src/generators/transition_generation.cpp"],
  "The transition engine family uses the R6-013 position-in-form cue to shape fills and pickups into section boundaries, as an opt-in, deterministic mode selected by the same `--engine-mode boundary-aware` flag that R6-200 adds to `studio reproduce` and `midigenesis mgl compile`; it may not call the R6-014 seam metric functions or the cadence classifier (held-out measures for E17)",
  ["core.r6_boundary_transitions", "cli.r6_engine_mode_transition"],
  "Mode is opt-in and deterministic per seed; songs with the mode off keep their hashes; no call from the engine to a held-out measure",
  ["core test report"],
  "Behaviour: transitions can respond to section boundaries without seeing the measures that judge them (C02-R3, C17-R3).",
  "The mode changes output when off, or the engine reads a held-out measure.",
  "R6-004 songs.",
  [("Default on?", "Opt-in until E17 reports."),
   ("One family only?", "Yes; the melody family is a separate feature.")],
  "mg_core generators (Qt-free): transition_generation.cpp gains an opt-in boundary mode for fills and pickups driven by the R6-013 cue; historical fixture hashes are preserved when the mode is off. A governance test fails if it calls the seam metrics or the R6-217 cadence checker; core tests check deterministic output at boundaries.")

