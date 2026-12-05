# Implementation Plan: Release tools: gate evidence and the quality gate

**Branch**: `feat/mg-858-release-tools-gate-quality` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/858-mg-858-release-tools-gate-evidence-and-the-quality-gate/spec.md`

## Summary

Port `scripts/gate_evidence_check.py` (MG-570) and `scripts/quality_gate.py` (MG-291) to two `mg_repo_check`
subcommands, `gate-evidence` and `quality-gate`, fold the Python harness `tests/scripts/test_quality_gate.py` into the
`quality-gate negative` mode, move every program start (git, gh, cmake, ctest, the quality probe) into two portable
CMake script drivers (`cmake/GateEvidence.cmake`, `cmake/QualityGate.cmake`), switch the four CTest registrations
(`governance.gate_evidence`, `governance.gate_evidence_negative`, `governance.quality_gate`,
`governance.quality_gate_negative`) to the drivers under the same names, prove parity old vs new, then delete the two
scripts and the harness in the switch commit and update every live caller.

## Technical Context

**Language/Version**: C++20 (MSVC today; portable standard library only), CMake >= 3.25, CTest

**Primary Dependencies**: the MG-836 `mg_repo_check` framework (registry, `Context`, `Cases`, `TempTree`,
`runCaptured`, `splitLines`); `tools/repo_check/helpers/py_json.h` (`py::Value` with key order, `py::loads`,
`py::dumps(indent, ensure_ascii)`, `py::eq`, `py::repr`); `tools/repo_check/helpers/xml_lite.h` (JUnit reader);
`tests/oracles/fileformat/sha256.h` (already linked into mg_repo_check) for log hashes; no new library

**Storage**: files only (ledger, gate manifests and logs, `ctest -N` lists, CI JSON, quality report and summary)

**Testing**: CTest; planted cases in the subcommands' framework self-tests (`governance.r6_repo_check_helpers`); the
old planted tables as the `selftest` mode of `gate-evidence` and the `negative` mode of `quality-gate`

**Target Platform**: Windows x64 now; code and CMake stay portable

**Project Type**: repository tooling (one CLI program plus two CMake script drivers)

**Performance Goals**: `governance.quality_gate` and `_negative` faster than the Python versions (119.8 s and 88.5 s in
the RP-172 profile): one read of every tracked file per process, literal-first matching instead of per-line regexes

**Constraints**: Qt-free, offline, `mg_repo_check` starts no process, no `cmd`/`powershell`/Windows API in new code or
CMake, same output lines and exit codes, forbidden terms and key prefixes only as fragments

**Scale/Scope**: 1,181 lines of Python tools plus a 150-line harness; 4 registrations; 2 drivers

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC + CMake presets; standard C++20 and CMake only |
| II Offline, deterministic core | Pass: no network in any test; mg_core untouched (no src/ change); the opt-in `--ci` query stays read-only |
| III Modular, safe integrations | Pass: tooling only |
| V Test-first, evidence-backed | Pass: planted cases written first and run red against stub rules; parity before deletion |
| VI Honest quality | Pass: verdicts measured on real runs of both tools; no quality claim added |
| VII Provenance, privacy | Pass: no credentials read (the key file is never opened); scan output never prints a term or key; evidence runs under the slot's `out/`; no home paths |

Re-checked after design: no violation.

## Project Structure

### Documentation (this feature)

```text
specs/858-mg-858-release-tools-gate-evidence-and-the-quality-gate/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/
├── r6_283_util.h          # batch-local helpers: fragment-built term/attribution/key matchers with Python \b and \s
│                          # semantics, NUL/LF list reading, sha256 of a file
├── gate_evidence.cpp      # subcommand gate-evidence: manifests, verify, revisions, selftest
└── quality_gate.cpp       # subcommand quality-gate: run, check, scan, negative
cmake/GateEvidence.cmake   # driver: commit lookups, ctest-list export, opt-in gh CI query, selftest HEAD
cmake/QualityGate.cmake    # driver: tracked list, commit messages, toplevel test, ctest -N json, probe, ctest junit run
tests/repo_check/
├── batches/r6-283.cmake   # the four registrations (driver tests that join MG_REPO_CHECK_REGISTRATIONS)
└── parity/r6-283.json     # parity record
tests/governance/CMakeLists.txt   # old gate_evidence registrations removed (pointer comment)
tests/regression/CMakeLists.txt   # old quality_gate registrations removed (pointer comment)
scripts/final_reconcile.py        # defines the forbidden-term fragments itself instead of importing quality_gate
docs/lab/engineering/...          # regression-and-ci.md, release-readiness-gate.md, release/quality-gate.{json,md},
                                  # register S940-S942 and source-register.md name the new commands
deleted: scripts/gate_evidence_check.py, scripts/quality_gate.py, tests/scripts/test_quality_gate.py
```

## Design

1. **gate-evidence** (contract: [contracts/cli.md](contracts/cli.md)). Same rules, order and messages as the script:
   `RESULT_RE`, `RETRY_RE`, `SUMMARY_RE`, `BAD_RE`, `COUNTED_BAD_RE`, `LIST_RE` and `GH_LOG_PREFIX` as std::regex
   (ECMAScript; the log patterns are ASCII; `re.I` of `BAD_RE` via `icase`; `\s` on ASCII logs), `REQUIRED` and
   `TEST_STEPS` tables, `read_json` with an optional BOM, `sha256` of log bytes, findings text identical including
   Python `repr` of `worktree_dirty` (`True`, `None`, `'x'`). Commit existence comes from `--known-commits FILE` (one
   40-hex sha per line, written by the driver after `git cat-file -e <sha>^{commit}` for each revision the
   `revisions` mode prints); without it `manifests`/`verify` exit 2. `selftest --head SHA` rebuilds the 26 planted
   cases of `_fixture` in temporary folders and prints the old summary line; the framework self-test runs the same
   table with a synthetic head plus extra cases (manifests mode, unreadable ledger, BOM manifest).
2. **Driver GateEvidence.cmake** (`cmake -P`, inputs `-DMG_RC_EXE -DROOT -DGIT [-DGH] -DMODE -DARGC/-DARG<i> [-DCI=ON]
   [-DWORK=dir]`): `manifests`/`verify` → run `revisions`, look each sha up with git in ROOT (or in the source tree when
   ROOT has no `.git`, as the script did), write the known list, run the mode; `verify` with `CI=ON` → `gh run list`
   and `gh run view` (read-only; the run pick of `fetch_ci` in `string(JSON)`), write `{"runs":..,"run":..}`, pass
   `--ci-json`; `ctest-list` → `git rev-parse --verify`, `git archive --format=tar -o`, `cmake -E tar xf`, configure
   `windows-msvc` and `windows-msvc-core`, `ctest --preset <p> -N` for windows-msvc-release, windows-msvc-core-debug and
   windows-msvc-core-release, names parsed and sorted, file written, temporary tree removed; `selftest` →
   `git rev-parse HEAD` then `gate-evidence selftest --head`. Exit code of mg_repo_check becomes the script's exit.
3. **quality-gate**. Same criteria tables (AUTOMATIC, OWNER, NOT_REQUIRED, TARGETS, MINIMUM_HUMAN_EVIDENCE built as
   `py::Value` in the script's key order), `evaluate`, `owner_criteria`, `limitations`, `build_report`, `to_markdown`,
   `check_report`, rejection texts verbatim (with Python tuple repr in the owner-status message). File list: `--files`
   (git ls-files, cached only, order kept, missing files kept for the count and the name check) means "tracked"; no
   list → pruned walk with SKIP_DIRS at any depth (sorted like `repo_files.list_files`). Commit messages from
   `--commits FILE` (raw `git log --format=%h%x00%B%x1e HEAD` output). Registered tests from `--registered FILE`
   (`ctest -N --show-only=json-v1` output) or `--registered-error TEXT`; probe from `--probe-output FILE --probe-exit N`.
   `run --junit FILE [--revision R]` writes the report with `py::dumps(rep, 1, false)` + LF and the summary.
   Scan matching (r6_283_util.h): terms are found case-insensitively by literal search for the first word, then the
   Python `\b` before it (Unicode word classification of the previous code point: ASCII alnum and `_`, other non-ASCII
   letters as word; general punctuation, Latin-1 symbols and spaces as non-word) and Python `\s+` between words
   (ASCII whitespace, `\x1c-\x1f`, U+0085, U+00A0, U+1680, U+2000-200A, U+2028/2029, U+202F, U+205F, U+3000). Key
   shapes by literal prefix then the pattern's tail. Results cached per root for the process, as the script did.
4. **quality-gate negative**: the 13 harness cases (tampered copies of the committed report written under the build's
   work folder, the two scan roots, the repository scan) in-process; prints `FAIL <case>: ...` lines and
   `quality-gate negative: OK (13 cases)`; the stale case needs `--registered`, otherwise it is reported as skipped,
   as unittest did.
5. **Driver QualityGate.cmake** (`-DMG_RC_EXE -DROOT -DGIT -DMODE=check|scan|run|negative [-DBUILD_DIR -DCONFIG
   -DPROBE -DPROBE_PROGRAM -DJUNIT -DJOBS -DFILE -DWORK]`): if `git rev-parse --show-toplevel` equals ROOT, writes
   `git ls-files -z` and the commit log files; with BUILD_DIR, runs `ctest --test-dir BUILD -C <config> -N
   --show-only=json-v1` (config = the report's `test_run.config`, else CONFIG); with PROBE runs it and saves its output
   and exit; `run` without JUNIT runs `ctest --test-dir BUILD -C CONFIG -E ^governance\.quality_gate --output-junit
   <BUILD>/quality-gate-junit.xml -j JOBS` first and passes `git rev-parse --short HEAD` as the revision.
6. **Registrations** (`tests/repo_check/batches/r6-283.cmake`): a batch-local function adds each test as
   `cmake -P <driver>` and appends `<name>\t<subcommand>` to `MG_REPO_CHECK_REGISTRATIONS` (as mg_add_repo_tool_check
   does). Pass expressions kept (`gate_evidence_check manifests: OK`, `self-test: OK`, `quality gate report: OK`);
   timeouts kept (600 s quality_gate, 1200 s quality_gate_negative; the gate_evidence pair had no TIMEOUT property and
   still gets none, so the preset/ctest default applies as before); `governance.quality_gate_negative` gains `quality-gate negative: OK` as pass
   expression and passes BUILD_DIR, CONFIG and the probe (`mg_core_tests quality_probe`) as the harness's environment
   did.
7. **Callers**: `scripts/final_reconcile.py` builds ATTRIBUTION/TERMS from its own fragments (same regexes);
   `handoff_text.h` comment names the new source; engineering docs and register entries name the subcommands and
   drivers; `quality-gate.json` evidence strings and the `quality-gate.md` header name `mg_repo_check quality-gate`.
8. **Parity** (`.autonomy/evidence/MG-858/parity_run.py`, evidence only, `python -I`, run with the old scripts present):
   phase old (before the report strings change) and phase new; cases: gate-evidence manifests on the current tree, the
   clean fixture, the 26 planted fixtures and the flaky fixture (built with the old module's `_fixture`, `verify
   --ci-json`), the no-list/no-CI fixture, both self-tests, an unreadable ledger, and `ctest-list` at HEAD (file bytes
   compared); quality-gate check on the current tree, each harness tamper (and the stale case with the build tree),
   scan on the current tree, the harness scan roots and extra planted edge inputs, and `run --junit` on a mini root
   (report and summary bytes compared after mapping the three renamed strings). Verdict = exit code, number of defect
   lines (`REFUSED`/`ERROR`/scan hits) and the first 16 hex digits of the sha256 of the sorted defect lines. Writes
   `parity.md` and `tests/repo_check/parity/r6-283.json`.

## Traceability

| Acceptance | CTest | Evidence |
|---|---|---|
| US1 1 | governance.gate_evidence | parity.md case gate-evidence/current-tree |
| US1 2-4 | governance.gate_evidence_negative (+ governance.r6_repo_check_helpers planted cases) | parity.md planted gate-evidence cases |
| US2 1-2 | governance.quality_gate | parity.md quality-gate/current-tree, scan cases |
| US3 1-7 | governance.quality_gate_negative | parity.md tamper and scan cases |
| US4 1 | (list diff) | .autonomy/evidence/MG-858/ctest-names-before.txt, ctest-names-after.txt, ctest-names.diff |
| US4 2 | governance.r6_repo_check_batch_parity | tests/repo_check/parity/r6-283.json |
| US4 3 | (search) | final report list of remaining mentions; .autonomy/evidence/MG-858/callers.txt |

## Assumptions

- The 26 planted cases plus clean, flaky and no-list fixtures are the gate-evidence negatives; the summary line still
  says 27 (len(cases) + 1), unchanged.
- `--known-commits` is the portable replacement for the in-process `git cat-file -e`; the driver performs exactly that
  call per revision, so the verdict is the same.
- The report's three renamed strings are the only intended content change; old ran on the tree before the rename, new
  after it (both "current tree" at their moment); the rename never changes a verdict.
- The `ctest -N` name lists before and after are written sorted under `.autonomy/evidence/MG-858/` and their diff is
  recorded.
- `governance.quality_gate_negative` stays in the PROCESSORS 4 list of tests/CMakeLists.txt (not edited, to avoid a
  conflict with the concurrent MG-857 batch); a later chore can drop it.
- Research-owned docs under docs/lab outside docs/lab/engineering (eng-support profiles, the scripts inventory, the
  plans and the round6 prompts) stay as written and are listed in the report.

## Known issues

- Unicode `\b`/`\s`/IGNORECASE are approximated by tables (design 3); Python's special case folds (dotless i, Kelvin
  sign, long s) are not reproduced. Parity on the current tree and planted edge inputs shows no difference.
- Analyze A4 (MEDIUM, accepted): the live `gh` query (CI=ON) cannot run in an offline test; its parsing path is
  covered through `--ci-json` parity cases and the driver's run pick is checked by hand only if the owner runs it.
- Analyze A3/A5 (LOW): the count-check regex is a prefix and also lists governance.quality_gate_negative (5 listed
  for 4 named, all present); FR-010 is verified by the T017 grep.
- argparse usage error texts are not reproduced byte for byte; usage errors still exit 2.
- Output encoding and newlines (found by parity, verdicts unaffected): gate_evidence_check.py wrote its verify `--out`
  report with the platform newline (CRLF on Windows; quality_gate.py already wrote LF) and the scripts printed in the
  locale code page (cp1252 here); the port writes LF and UTF-8 on every platform, and the drivers pass `ENCODING UTF-8`
  to execute_process so CMake does not re-decode the output in the OEM code page. parity.md compares files after newline
  normalization and decodes each side in its own encoding.
- The ctest-list driver mode prints its progress lines via CMake `message()` (standard error) instead of standard
  output; same text, identical list file; no test runs this lead step.
