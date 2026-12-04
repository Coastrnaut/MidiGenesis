# Implementation Plan: Preregistered experiment runner

**Branch**: `feat/mg-666-experiment-runner` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/666-mg-666-preregistered-experiment-runner/spec.md`
(MG-666, R6-002; predecessors R6-001, R6-003 (MG-645), R6-061 (MG-662), R6-249 (MG-651, in progress, disjoint files),
R6-250 (MG-652))

## Summary

One stdlib Python runner, `python -I scripts/r6/run_experiment.py Exx`, runs every Round 6 experiment. It reads the
frozen entry verbatim from docs/lab/round6/experiments-r6.md, refuses a changed entry hash, refuses unvalidated
statistical methods before confirmatory runs, refuses registered runs on any build other than the R6-230 evidence build
(checked through every CLI's `--version --json`, never binary sha256), refuses registered runs while the frozen
claim-table rules are missing or changed, calls product behaviour only through the studio CLI, and writes a manifest
(reuse key), attempt log, deviation log and a result with one outcome word (`support|null|contrary|not_estimable|
not_run`), estimate, interval, raw p and MDE. It never computes Holm. A stdlib statistics package scripts/r6/stats/
reproduces the semantics of include/midigenesis/analysis/paired_stats.h, proven by a Qt-free parity program in the
mg_core_tests runner. The feature also freezes docs/lab/engineering/rounds/round6/claim-table-rules.md.

## Technical Context

**Language/Version**: Python 3 (`python -I`, standard library only) for the runner, package and tests; C++20 (MSVC) for
one test program in the `mg_core_tests` runner (links mg_core only)
**Primary Dependencies**: shipped binaries `midigenesis` (for `--version --json`, MG-645), `midigenesis_ws`,
`midigenesis_ws_mcp`, `midigenesis_studio_core` (studio CLI, MG-662); mg_core `paired_stats.h` for parity
**Storage**: files: results under docs/lab/engineering/rounds/round6/results/E-NN/ (registered) or a dry-run folder
**Testing**: CTest: nine Python governance tests (governance.*) and one Qt-free core test (core.*)
**Target Platform**: native Windows x64 (Git Bash or PowerShell drives it)
**Project Type**: command-line research tooling in a desktop application repository
**Performance Goals**: the governance tests complete in under 120 s each on the slot machine (not gated beyond ctest
TIMEOUT 300)
**Constraints**: offline (no sockets, no provider), no credentials, no home-directory path in outputs (paths written
relative to the root or as given), mg_core Qt-free, exit codes only from the R6-061 table, `python -I`
**Scale/Scope**: one runner, one statistics package, one rules file, one frozen file, ten named tests

## Constitution Check

- I Native Windows toolchain: only MSVC/CMake for the parity program; Python is the existing stdlib test tooling. PASS
- II Local-first, offline, deterministic core: runner offline; bootstrap seeded (20261203) with the core's RandomStream
  algorithm; mg_core untouched (no src/ change). PASS
- III Safe optional integrations: no provider path; recorded LLM data only through the R6-220 loader (later features). PASS
- IV Verified MIDI correctness: not affected (the runner only calls the studio CLI). PASS
- V Test-first: each named test is written and seen failing before the code it guards. PASS
- VI Honest quality: null, not_estimable and not_run reported with reasons; MDE always stated; no Holm-adjusted value
  presented as a raw result. PASS
- VII Provenance/privacy/licence: manifests record provenance; no credentials; no attribution; MIT unchanged. PASS
- Round 6 rules: studio CLI only, JSON in and out; no new exit code. PASS

## Design

### Runner command (contracts/runner-cli.md)

```text
python -I scripts/r6/run_experiment.py Exx [--bin-root DIR | --dev-bin DIR] [--dry-run] [--mock]
       [--use-fallback] [--seeds LIST] [--out DIR] [--evidence-dir DIR] [--root DIR] [--clock UTC]
```

- Mode: `registered` when `--bin-root` is given without `--dry-run`/`--mock`; otherwise `dry` (never of record).
  `--mock` implies dry and sets `ctx.mock` for the analysis's mock path. `--dev-bin` (dry only) gives one folder of
  binaries for every configuration (the slot build).
- `--root` (default: the repository containing the script) is the tree whose entries, frozen file, rules, validated
  methods, evidence-build record, fixture manifest, analyses and results are used; tests plant a temporary root.
- Pipeline, in order (the first failing step ends the run with outcome `not_run: <code>`, exit 7, result files still
  written): (1) entry lookup (unknown id: exit 2, nothing written); (2) entry hash equals the Index hash and the frozen
  file's hash (`freeze_mismatch`); (3) analysis module `scripts/r6/<eNN>/analysis.py` exists (`analysis_missing`);
  (4) registered only: claim-table rules frozen (`rules_not_frozen`); (5) registered only: evidence build
  (`wrong_build`); (6) registered only: fixture manifest present and its set hash equal to the record's
  (`fixture_mismatch`); (7) registered only: driving tree clean (`dirty_tree`); (8) confirmatory entries: method gate
  (`method_not_validated`, or the fallback as a logged deviation with `--use-fallback`); (9) analysis; (10) result
  validation (exit 5 on a malformed analysis result: the result file then records `not_run: invalid_result` and names
  the missing or forbidden field).
- Output folder: registered `<root>/docs/lab/engineering/rounds/round6/results/E-NN/` (refuses, exit 7 and writes
  nothing, when result.json already exists there); dry `--out` or `<root>/out/r6-dry/E-NN/` (overwritten). Files:
  manifest.json, attempts.jsonl, deviations.md, result.json, result.md. `--evidence-dir` receives a copy plus
  runner-run.json (command, exit code, sha256 of each file).
- Exit codes (R6-061 table): 0 analysis ran (support, null, contrary, not_estimable); 2 usage; 3 io; 5 invalid
  analysis result; 7 refused (every not_run, overwrite of a recorded result).

### Entry parsing (scripts/r6/runner/entry.py)

- Entry text: from the line `## Exx` up to, not including, the next line starting with `## `, trailing newlines
  removed; sha256 of its UTF-8 bytes (line endings as in the file read in binary and decoded as UTF-8; CRLF
  normalised to LF before hashing so a checkout with autocrlf hashes the same as the committed LF file).
- Index hash: the Index table row `| [Exx](#exx) | ... | \`<sha>\` |` (last column).
- Fields: `- **<Name>**: <value>` lines; recorded: Evidence weight, Claim family (Holm), Claim reasons it may move,
  Methods (R6-127 ids), Fallback method, Support predicate, Build configuration per arm, Seeds and pinning, Back to the
  paper if supported/null/contrary. Methods split on commas; `none` = empty. Family `none ...` = null. Configurations:
  every token in {release, core-release, fp-fast-probe} found in the build field (default release).
- Confirmatory = weight `contrast` (an inferential primary). Census, check, by_construction and reanalysis entries skip
  the method gate.

### Frozen file (scripts/r6/runner/frozen.json, contracts/frozen-file.md)

`{schema: "midigenesis.r6.runner_frozen.v1", runner_version, claim_table_rules: {path, sha256}, entries: {Exx: sha}}`.
Written by `python -I scripts/r6/runner/freeze.py --write` (add-only: refuses to change an existing entry hash or the
rules hash once recorded; new Index entries are appended). governance.r6_claim_table_rules_frozen checks the rules hash
and the required rule statements; governance.r6_runner_refuses_changed_hash checks that every Index hash equals the
frozen hash and that a planted one-character change is refused.

### Method gate (contracts/validated-methods.md)

scripts/r6/stats/validated_methods.json is written by R6-127 (not by this feature):
`{schema: "midigenesis.r6.validated_methods.v1", methods: {<id>: {status: "validated"|"failed", ...}}}`. Absent file or
absent id = not validated. Refusal names every refused method. With `--use-fallback` the run continues only when the
fallback is `descriptive` or validated; deviations.md then logs "method <ids> refused (not validated); fallback <id>
used", the manifest records `methods_refused` and `fallback_used`, and `ctx.fallback_active` is true.

### Evidence build check (contracts/evidence-build.md)

docs/lab/engineering/rounds/round6/evidence-build.json is written by R6-230:
`{schema: "midigenesis.r6.evidence_build.v1", source_commit, fixture_set_sha256, configurations: {<name>: {preset,
build_type, fp_mode, qt, compiler, engine_version, clis: [..]}}}`. Binaries at `<bin-root>/<name>/<cli>.exe`
(`<cli>` without .exe off Windows). For each configuration the entry uses, every listed CLI must exist and its
`--version --json` must report `sourceCommit == source_commit`, `buildType == build_type`, `fpMode == fp_mode`,
`qt == qt`, `compiler == compiler`; the first difference is named in the reason (`wrong_build: <cli> <config> <field>
<got> != <want>`). Binary sha256 is recorded as `informational` only. The manifest's compiler, flags, build type, Qt
flag, engine version and preset come from these outputs (dry runs record what the dev binaries report).

### Studio CLI calls (scripts/r6/runner/context.py)

`ctx.studio(config, program, args, request=None, timeout=300)` runs `<bin>/<program> studio <args> --json` (program
`midigenesis_ws` or `midigenesis_studio_core`, refused otherwise), parses the mg.studio.cli/1 envelope and appends one
attempts.jsonl line `{kind: "call", program, config, args, exit, ok, error_code, envelope_sha256}`; arguments that are
paths are written relative to the root when inside it. `ctx.exclude(unit, reason)` appends `{kind: "exclusion"}`.
Child processes get PATH with the Qt bin folder appended when `<bin>/../CMakeCache.txt` names Qt6_DIR (dev builds); the
evidence tree has the Qt runtime deployed beside the binaries.

### Analysis module contract (contracts/analysis-module.md)

`scripts/r6/<eNN>/analysis.py` defines `analyze(ctx) -> dict` returning `{outcome, reason?, coverage?, primary:
{metric, estimate, interval, interval_method, p_raw, test, sided, mde, mde_unit, n, support_predicate_raw},
secondaries?: [...]}`. The context gives entry fields, mode, mock flag, seeds, fixture paths, root, fallback state and
the studio/exclude helpers.

### Result validation and rendering (scripts/r6/runner/result.py, contracts/result.md)

- `outcome` in the five words; support/null/contrary need `primary.estimate` (number), `primary.mde` (number for
  contrast entries; a number or a string beginning `not_applicable` for census/check/by_construction/reanalysis),
  `primary.interval` (two numbers) for contrast entries, `primary.p_raw` (number in [0,1]) for contrast entries;
  not_estimable needs `reason` and a non-empty `coverage` list; not_run needs `reason`.
- Forbidden in the primary block: any key matching `holm|adjust` (case-insensitive) (raw p only).
- result.json adds entry id, entry sha256, mode, weight, family, moves, support_rule and `paper_consequence` (the
  entry's `Back to the paper if supported|null|contrary` text for those outcomes, null otherwise).
- result.md renders: outcome line, estimate, interval, raw p, MDE ("MDE at the achieved n: ..."); not_estimable as
  "Not estimable: <reason>" with the coverage table; not_run as "Not run: <reason>". The words "null" and
  "not distinguished" are never used for not_estimable or not_run.

### Statistics package (scripts/r6/stats/, README.md lists differences to docs/lab/paper/exp/stats.py)

`wilson`, `RandomStream` (xoshiro256** with splitmix64 seeding, `below`, `range`: the core's algorithm),
`quantile7`, `wilcoxon_signed_rank` (paired_stats semantics; adds one-sided `p_greater`/`p_less`), `rank_biserial`,
`bootstrap_rank_biserial` (bit-identical resampling to the C++), `holm` (cells with None = not run, p = 1; step-down,
ties by input position), `bootstrap_ci` (10,000 resamples, seed 20261203, quantile7 percentiles), `mcnemar_exact`,
`spearman`, `spearman_bootstrap_ci`, `kendall_tau_b`, `mean`, `median`. Holm exists for R6-090; the runner never calls
it.

### Parity (tests/r6/runner/stats_parity.cpp; program `r6_stats_parity` in mg_core_tests)

- `r6_stats_parity write <vectors.json> <out.json>`: for every vector writes Wilcoxon fields, rank-biserial, quantile7
  at the listed probabilities, bootstrap rank-biserial (resamples and seed from the fixture) and Holm results of the
  listed families (doubles printed with 17 significant digits).
- `r6_stats_parity reference <published.json>`: checks the published worked examples and prints
  `r6_stats_parity_reference: OK` (core.r6_stats_parity_reference, every preset).
- governance.r6_stats_parity runs `write`, compares with the Python package (|a - b| <= 1e-12 relative or absolute;
  bootstrap equality), checks the Python package against the same published examples (plus Wilson against Newcombe 1998)
  and plants one perturbed value that must be reported.
- Published worked examples (tests/r6/runner/fixtures/published_examples.json): Wilcoxon one-sided paired test on the
  Hollander and Wolfe depression data as worked in R's `wilcox.test` help page (V = 40, p = 0.01953); exact Wilcoxon
  critical values for n = 10 from the standard tables; Holm step-down decisions of the worked example of the Holm-Bonferroni
  method (p = 0.01, 0.04, 0.03, 0.005); quantile type 7 of 1..10 (R `quantile` help, Hyndman and Fan 1996); Wilson
  95% intervals from Newcombe 1998 Table I (Python only, no C++ counterpart).

### Claim-table rules (docs/lab/engineering/rounds/round6/claim-table-rules.md)

States: support threshold per entry = its `support_rule` evaluated on the Holm-adjusted p by R6-090; per reason,
`newly backed` needs at least one contrast entry of that family whose rule holds on the Holm-adjusted p and no contrast
entry of that family with outcome contrary; any contrary outcome gives `measured: contrary`; only null outcomes give
`measured: null`; census, check, by_construction and reanalysis entries never change a status; Holm's m is the
preregistered number of members, not_run or not_estimable members count with p = 1 and are named; the round-level
threshold (at least six reasons newly backed) with Holm across all registered primaries (m = number of registered
primaries with a claim family); the per-reason families stay as they are; no recorded outcome is re-evaluated.

## Project Structure

```text
scripts/r6/run_experiment.py            # entry script (sys.path insert, then runner.main)
scripts/r6/runner/__init__.py           # RUNNER_VERSION
scripts/r6/runner/{entry,build_check,context,result,cli}.py
scripts/r6/runner/freeze.py             # add-only frozen-file writer
scripts/r6/runner/frozen.json
scripts/r6/stats/__init__.py, README.md
docs/lab/engineering/rounds/round6/claim-table-rules.md
tests/r6/runner/stats_parity.cpp
tests/r6/runner/plant.py                # builds planted roots (entries, analyses, records, git init)
tests/r6/runner/test_*.py               # the nine governance tests
tests/r6/runner/fixtures/{entries.md, analyses/*.py, parity_vectors.json, published_examples.json, song.mgl}
tests/core/CMakeLists.txt               # core.r6_stats_parity_reference (+ program)
tests/governance/CMakeLists.txt         # nine governance tests
```

## Assumptions

- Analysis modules live at `scripts/r6/<eNN>/analysis.py` (lower-case entry id), so each experiment feature adds its
  own folder under scripts/r6 (consistent with E02's scripts/r6/e02/segment_notes.py); a missing module is
  `not_run: analysis_missing`.
- validated_methods.json and evidence-build.json do not exist yet (R6-127, R6-230). This feature fixes their contracts;
  until they land, confirmatory runs are refused and registered runs are refused as wrong_build (safe default).
- The method gate also applies to dry runs, so a dry run shows the same refusal a registered run would get.
- The clean-tree check uses `git status --porcelain` (untracked files count), as P6 states.
- Seeds default to the fixture manifest's `run_seeds`; `--seeds` overrides and the override is a logged deviation in
  registered mode.
- `--clock` fixes start/end UTC for byte-identical test output.
- Dry-run folders default under the gitignored out/; the runner never writes under .autonomy (the MG-664 single-reader
  scan forbids naming it in scripts/r6); the evidence copy goes to the folder given with `--evidence-dir`.
- Wilson/McNemar/Spearman/Kendall have no C++ counterpart; parity covers paired_stats.h only, and R6-127 validates the
  rest against published references.

## Known issues

- Analyze round 1 (2026-12-04): fixed HIGH F1 (FR-003 vs overwrite edge case) and MEDIUM C1 (FR-011 vs version
  checks), C2 (analysis_missing untested), C3 (FR-016/FR-017 untested), C4 (overwrite refusal untested); round 2 found
  0 CRITICAL/HIGH.

- LOW: the evidence-build and validated-methods contracts are fixed here before their writers exist; R6-127/R6-230 must
  follow contracts/evidence-build.md and contracts/validated-methods.md or amend them with a new MG id.

## Complexity Tracking

No constitution violations.
