# Implementation Plan: mg_ledger evidence, owner-review, baseline and CI evidence

**Branch**: `feat/mg-839-ledger-cpp-part3` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/839-mg-839-mg-ledger-evidence-owner-review-baseline-and-ci/spec.md`

## Summary

Add four command families to the portable C++ program `mg_ledger` (MG-837): `evidence` (port of
scripts/feature_evidence.py), `owner-review` (port of `ledger.py owner-review`), `baseline freeze|check|report` (port of
scripts/baseline_check.py) and `ci-evidence record` (port of scripts/ci_evidence.py, offline: it reads the owner's `gh`
export). A new `cmake -P` differential driver proves the generated pages byte-identical to the Python output on scratch
copies of the real ledger and on planted variants (`governance.r6_ledger_cpp_evidence_diff`). The CTest checks
`governance.owner_review`, `governance.baseline_integrity`, `governance.baseline_report`, `governance.ci_evidence` and
`governance.baseline_negative` keep their names and move onto `mg_ledger`; the two Python harnesses
(tests/scripts/test_ci_evidence.py, tests/scripts/test_baseline_check.py) become CMake drivers plus fixtures. After
parity, scripts/ci_evidence.py is deleted in the commit that switches its test.

## Technical Context

**Language/Version**: C++20 (MSVC 19.5x, portable standard library only); CMake 3.28 script mode for drivers
**Primary Dependencies**: none beyond the MG-837 `mg_ledger_lib` (ordered JSON, Python value semantics, text, SHA-256,
popen git)
**Storage**: files only: `.autonomy/ledger.json` (read), `.autonomy/baseline/*.json`, generated Markdown pages
**Testing**: CTest; `cmake -P` drivers under tests/ledger_cpp/; the differential driver calls Python 3 (reference)
**Target Platform**: Windows x64 (MSVC presets); code stays portable (no platform headers outside process.cpp)
**Project Type**: repository tool (never installed)
**Performance Goals**: each report under 5 s on the 3.4 MB ledger; differential test under 600 s
**Constraints**: byte-identical output; offline; Qt-free; no writes to the live ledger or real pages in tests
**Scale/Scope**: ~900 ledger records; 136 historical records with ~1,160 cited evidence files

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets; no new toolchain. PASS
- II Offline, deterministic core: no network (ci-evidence reads a file; `gh` is never started); mg_core untouched. PASS
- III Modular engines: separate tool target, links neither Qt nor mg_core. PASS
- V Test-first: named tests are written and seen failing before the commands exist (tasks.md). PASS
- VI Honest quality: parity recorded with both verdicts; no claim beyond the compared cases. PASS
- VII Provenance/privacy: evidence holds hashes, exit codes and case names only. PASS
- No attribution, MIT preserved. PASS

Post-design re-check: unchanged, PASS.

## Design

### Commands (`tools/ledger/`, new files only; main.cpp gets one dispatch hook)

- `reports.h/.cpp`: `renderFeatureEvidence(doc, root)` and `renderOwnerReview(doc)`; helpers for `cell`, `link`,
  test tokens, script-test map (std::regex over tests/CMakeLists.txt and tests/*/CMakeLists.txt sorted as Python's
  Windows path order: case-insensitive), round bounds, Unicode whitespace split/strip, `splitlines` count, the
  case-insensitive decision regex (ASCII plus Python's extra equivalences i/U+0130/U+0131, k/U+212A, s/U+017F).
- `pyjson.h/.cpp`: Python `json.dumps` variants not in MG-837: `sort_keys`, `ensure_ascii=False`, compact separators
  (`canon`) and indent=2 with sort_keys.
- `baseline.h/.cpp`: `freeze`, `check`, `report` with the same messages; git through `runGit` (`git show REV:path`,
  `git rev-parse REV`) in the repository root (the global `--root`), data from the subcommand `--root`.
- `ci_evidence.h/.cpp`: `record`; reads `--from-json` (universal newlines, strict UTF-8), applies the refusals, writes
  `ci-run-<id>.json` (indent 2, ASCII escapes, platform newline as Python text mode); `recorded_by` is
  `mg_ledger ci-evidence`.
- `reports_cli.h/.cpp`: argument parsing for the four families and `dispatchReportCommand(cmd, args, root, rc)`;
  main.cpp calls it before its own commands (one added line plus include, minimal conflict surface with MG-838).
- Output paths and messages: printed relative paths use the platform separator where Python prints a `Path` with
  `str()` (feature evidence, baseline report and freeze, ci-evidence), forward slashes where Python uses `as_posix()`
  (owner review). Stdout encoding and failure follow MG-837 (`encodeStdout`: cp1252 on Windows).
- Test hook: `--out FILE` for `evidence` and `owner-review` writes/checks FILE instead of the real page, so the
  differential test never touches the real pages. `MG_LEDGER_PATH` selects the ledger for both (as for ledger.py).
- Helper for the baseline negative driver: `baseline evidence-paths [--root DIR]` prints every evidence path the
  records MG-001..MG-136 cite (so the CMake driver can copy them without parsing the 3.4 MB ledger with string(JSON)).

### Tests (`tests/ledger_cpp/`)

- `reports_diff.cmake` (`governance.r6_ledger_cpp_evidence_diff`): for the real ledger and every case file in
  `cases/reports/*.cmake` (same case convention as MG-837: edit `doc`), writes `py/` and `cpp/` copies; Python
  reference: an inline `python -I -c` that imports scripts/feature_evidence.py, scripts/ledger.py and
  scripts/baseline_check.py from the repository and writes `render()`, `render_owner_review()` and `build_report()`
  output with the same `write_text(..., newline="\n")` call; C++: `mg_ledger evidence --out`, `owner-review --write
  --out`, `baseline report --root <case root>`; compares four files by SHA-256. Also compares the check modes on the
  real tree (`feature_evidence.py --check` vs `mg_ledger evidence --check`; `ledger.py owner-review --check` vs
  `mg_ledger owner-review --check`, plus a one-byte edited page through `--out`), and writes a Markdown report.
- `baseline_negative.cmake` (`governance.baseline_negative`): builds one scratch evidence root (ledger, digest, cited
  evidence via `baseline evidence-paths`), then runs the 13 planted cases of the old harness with `mg_ledger baseline
  check --root R --no-git` (and report/freeze cases), restoring the root after each; asserts exit codes and messages.
  With `-DPARITY=ON -DPYTHON=...` it also runs `baseline_check.py` on every case and writes both verdicts (parity mode,
  used once for parity.md; not registered).
- `ci_evidence.cmake` (`governance.ci_evidence`): fixture exports in `fixtures/ci/*.json`; runs `mg_ledger ci-evidence
  record` per case, asserts exit codes, `REFUSED` reasons, absence of the file on refusal, and the written fields with
  `string(JSON)`. Parity mode as above for scripts/ci_evidence.py before its deletion.
- Registration: tests/ledger_cpp/CMakeLists.txt gains a separate MG-839 block; tests/governance/CMakeLists.txt loses
  the five old `add_test` lines (names move, not change). `governance.owner_review`, `baseline_integrity` and
  `baseline_report` run `mg_ledger` directly with `PASS_REGULAR_EXPRESSION` on the success line.

### Files

tools/ledger/{reports,pyjson,baseline,ci_evidence,reports_cli}.{h,cpp}, tools/ledger/CMakeLists.txt (sources),
tools/ledger/main.cpp (hook), tests/ledger_cpp/{reports_diff,baseline_negative,ci_evidence}.cmake,
tests/ledger_cpp/cases/reports/*.cmake, tests/ledger_cpp/fixtures/ci/*.json, tests/ledger_cpp/CMakeLists.txt,
tests/governance/CMakeLists.txt; deleted: scripts/ci_evidence.py, tests/scripts/test_ci_evidence.py,
tests/scripts/test_baseline_check.py.

### Evidence

`.autonomy/evidence/MG-839/ledger-diff.md` (differential report), `parity.md` (both verdicts per case for the baseline
and CI checks, the ctest -N name diff), `named-tests.log`/`full-release.log` summaries with sha256 and revision.

## Assumptions

- A1 (reversible lead decision): `feature_evidence.py`, `ledger.py owner-review` and `baseline_check.py` stay; they are
  CLAUDE.md-mandated or called by live tools (generated_files.py, round3_migration_check.py, final_reconcile.py,
  tests/scripts/test_ledger_extend*.py import feature_evidence). Deletion belongs to the R6-264 cutover. Only
  ci_evidence.py (no caller besides its harness) is deleted here.
- A2: messages printed by the C++ commands are the Python texts, including the hints that name the Python commands, so
  verdict lines compare equal; R6-264 rewrites them with the cutover.
- A3: `recorded_by` in CI evidence names `mg_ledger ci-evidence` (true provenance); the only intended byte difference
  in the CI evidence file, recorded in parity.md.
- A4: the baseline check's timing suffix is excluded from comparison; Python exception texts (e.g. `cannot read ledger
  or digest: [Errno 2] ...`) are matched by exit code and prefix only.
- A5: Python stops with an exception on malformed field types; the C++ tool exits 1 with nothing on stdout (MG-837
  convention). Planted cases cover well-typed ledgers.
- A6: the differential reference for page bytes calls the generators' render functions in-process (the scripts write
  only to the real paths); the write call is the same `write_text(text, encoding="utf-8", newline="\n")`.
- A7: "names unchanged" means every existing name stays; the one added name is `governance.r6_ledger_cpp_evidence_diff`.

## Known issues

- K1: MG-838 edits tools/ledger/main.cpp and CMakeLists.txt in parallel; expected small merge conflict in the source
  list and dispatch.
- K2: Unicode classes (whitespace, lower) follow the MG-837 approximations for rare scripts.
- K3: The committed feature-evidence.md is stale on main independent of this feature (lead regenerates); the real-tree
  `--check` comparison therefore compares the two tools' verdicts (both exit 1 today), not a fixed expected verdict.
- K4 (analyze LOW I1, resolved by K3 wording).
- K5 (implementation): the `baseline freeze` success path (writing a new digest) has no live comparison: no revision
  reachable in this clone holds exactly MG-001..MG-136 (the default snapshot 6de8bf2 is absent; the digest snapshot's
  ledger has more records). Both refusal paths agree (parity.md); the writer reuses the indent-2 sorted dump that the
  baseline report comparison covers.
- K6 (implementation): MG-838 (merged in parallel) added its own compact canonical dump (`canon.h`); MG-839's
  `pyjson.h` covers the same compact form plus indent-2 sorted output. Consolidate in a later mg_ledger feature.
- K7 (implementation): research tool docs/lab/eng-support/tools/rp172_run.py still names the deleted harness
  tests/scripts/test_baseline_check.py (research-owned; reported to the lead, not edited here).
- K8 (implementation): the CTest registration switch landed one WIP commit before the deletion of the two unregistered
  harness files (parity.md deviation); no commit ran both or neither registration.

## Complexity Tracking

None.
