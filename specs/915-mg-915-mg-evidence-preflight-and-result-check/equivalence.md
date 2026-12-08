# Equivalence log: `mg_evidence preflight`, `result check|wording`, `deviations`, `deviation-summary` and `mg_evidence_poll` (MG-915)

Research equivalence-checklist sections 1 and 5 (D/S/P inputs only). The Python these commands replace,
scripts/experiments/run_experiment.py (Run.check_freeze .. Run.check_methods, check_cluster_counts, validate,
wording_problems, deviation_report, deviation_summary, the endpoint poller) and evidence.py wording, is unchanged in
this branch. The oracle is that Python itself: tests/evidence/runner/runner.cmake runs it on its own copy of every
planted input (`python -I scripts/experiments/run_experiment.py ...`, `evidence.py wording ...`, and three short helper
scripts it writes into its work folder: the preflight report rebuilt from the run folder's manifest.json and
result.json, `validate()` plus `Run.check_cluster_counts` on one result, nothing else). `-DMODE=live -DUPDATE=ON`
pinned the records into tests/evidence/runner/expected/ (50 files: 48 cases plus the two deviations.md files --write produced). evidence.r7_preflight and
evidence.r7_result_check compare against those pins without Python; governance.r7_runner_parity runs the Python live
whenever Python is found.

A record is the exit code and stdout with CRLF turned into LF. The informational binary sha256 of the stand-in CLI
becomes `<sha>` and the test source folder `<SRC>` (both vary per build tree).

## Inputs by class

| class | inputs | used for |
|---|---|---|
| S | tests/evidence/runner/plant/repo: a planted repository with a three-entry experiments file (E01 check census, configurations release and core-release; E02 contrast with methods m_ok and m_bad, fallback descriptive; E03 contrast with m_ok, fallback sign_test), frozen.json and the multiplicity registry freeze.py wrote for it, validated_methods.json, evidence-build.json, a fixture manifest, analysis modules returning not_run, declarations for e11-e14 and e16 | preflight (19), deviations (11) |
| S | tests/evidence/runner/plant/version.json and the stand-in CLI mg_evidence_standin_cli (prints the version.json beside it on `--version --json`) in a temporary --bin-root below the test's work folder | registered-mode preflight |
| P | planted edits of repository copies, each a fresh git repository committed with fixed names and dates: changed entry byte, registry edit, analysis module removed, unvalidated method, fallback, unvalidated fallback, rules edited, evidence-build record removed, version mismatch, CLI answering non-JSON, CLI missing, configuration folder missing, two configurations, fixture manifest changed, dirty tree | preflight (19) |
| P | tests/evidence/runner/results/*.json: 16 results (not an object, bad outcome, not_run without reason, not_estimable without coverage, no primary, incomplete contrast, p out of range, census without mde, mde statement, adjusted and unkeyed p, valid, cluster counts low / ok / census, bool estimate, valid not_estimable) | result check (16) |
| P | tests/evidence/runner/md/*.md: clean, CRLF, bare null, null with margin, null with MDE, overclaim, quoted, significant | wording (3 groups) |
| P | tests/evidence/runner/runs/d_*: seven run folders (clean, mixed findings, refused, missing outputs, undeclared, early stop, no manifest) | deviations (7), summary (1), --write (2 + 2 written files) |

None of these is out/r6-holdout, its backup, the evidence-build bin root or a registered entry run; no entry analysis
is run on registered inputs and no provider is called. Registered-mode cases use a --bin-root without --dry-run or
--mock only under research checklist 5.1: the root is a temporary folder below the test's own work folder, made from
the S inputs above; every output stays inside it; the paths out/, the evidence-build bin root and the holdout never
occur in it.

## Verdicts

| case group | result |
|---|---|
| preflight: steps, details, refusal code and reason, mode, deviations, provenance (dry and registered), method gate, fallback, exit 0/7 | equal (19/19) |
| result check: validate() problems in order, cluster-count reason, outcome | equal (16/16) |
| result wording: rows per file sorted by line, CRLF input, exit 0/5/3 (all, clean, one file missing) | equal (3/3) |
| deviations: findings D1-D10 and X1-X6, counts, not_declared, not_checked, registry text | equal (7/7) |
| deviation-summary and deviations --write (section merge; written deviations.md bytes) | equal (1/1, 2/2, files 2/2) |
| usage errors (--bin-root with --dev-bin, a malformed id, an unknown entry): exit 2 | checked in runner.cmake |
| mg_evidence_poll self-test (Windows): loopback listener seen in the owner-pid tables, bound-only socket seen by the Bound sweep | passed |

Live run 2026-12-07 (Python 3.12.10): `r7_runner_parity: OK (48 cases, mode live)`; pinned: `r7_runner: OK (48 cases, mode
pinned)`. Paths of the wording rows are written with `/` after `<SRC>` (Windows prints native separators).

## Known differences

- The Bound sweep of the endpoint poller: run_experiment.py reads bound-only TCP sockets through one PowerShell query
  (`Get-NetTCPConnection -State Bound`) once a second. mg_evidence_poll keeps that same query and interval (research
  D3 asked for no PowerShell; the owner-pid TCP tables iphlpapi exposes do not list sockets that are bound but neither
  listening nor connected, so dropping PowerShell would lose the bound-only row the planted child holds). The 100 ms
  owner-pid table sampling is read directly through iphlpapi, as run_experiment.py does. The self-test proves both on a
  loopback listener and a bound-only socket; off Windows the outcome is not_supported (never zero endpoints).
- The poller's start check runs on pid 0 (three tries, 2 s apart) instead of the poller's own pid, which mg::platform
  does not expose; it proves the tables and the sweep can be read before the command starts.
- The preflight report is rebuilt from the run folder by the oracle helper, because run_experiment.py has no
  preflight-only mode: after a passing preflight it runs the planted analysis (which returns not_run) and exits 7.
  The pinned exit is the one the checks decide (0 pass, 7 refused).
- Problem order follows key order (mg::Json maps) where Python follows insertion order; the planted results are
  key-sorted, as the results the pipeline writes (sort_keys).
- Regular-expression classes are ASCII; the wording guard's margin scan counts code points, as Python does.
- Files: the task list named tools/evidence/result_check.cpp and tools/evidence/poll/poll_windows.cpp; validate, the
  cluster gate and the wording guard live in tools/evidence/runner_checks.cpp beside the preflight steps, and the
  Windows table reading is the shared probe library mg_offline_os (tools/repo_check, the one place the tooling
  portability rule allows the Windows network libraries). Expected records live in tests/evidence/runner/expected/.

## Path-map row proposals

| old path | new command | commit | tests |
|---|---|---|---|
| scripts/experiments/run_experiment.py Run.check_freeze .. check_methods (row O3) | `mg_evidence preflight` | (this branch) | evidence.r7_preflight, governance.r7_runner_parity |
| run_experiment.py validate, check_cluster_counts (row O3) | `mg_evidence result check` | (this branch) | evidence.r7_result_check, governance.r7_runner_parity |
| evidence.py wording / run_experiment.wording_problems (row O5) | `mg_evidence result wording` | (this branch) | evidence.r7_result_check, governance.r7_runner_parity |
| run_experiment.py deviation_report, deviation_summary | `mg_evidence deviations`, `mg_evidence deviation-summary` | (this branch) | evidence.r7_result_check, governance.r7_runner_parity |
| run_experiment.py endpoint poller (E15) | `mg_evidence_poll run`, `mg_evidence_poll self-test` | (this branch) | evidence.r7_endpoint_poller |

## Note after the main merge of 2026-12-07 (MG-934)

Main changed `Run.check_cluster_counts` to add `ctx.cluster_bootstraps` (counts reported by `mg_evidence entry analyze`, MG-934) to the `stats.CLUSTER_BOOTSTRAPS` list. `mg_evidence result check --clusters` takes the merged list, so the rule is unchanged. The live oracle passes an empty `ctx.cluster_bootstraps` and gives every count through `stats`. The pinned cases do not change.
