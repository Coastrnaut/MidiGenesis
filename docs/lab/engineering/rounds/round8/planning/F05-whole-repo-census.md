# R8F05 planning note: whole-repo census and `mg_repo_check test-census` (G1, slot-2)

Static planning plus registration-only data collection. No MG ids, no bind, no Spec Kit, no test runs, no timing runs.
Branch `round8/plan-g1-census`, census input revision **`e2e2415c624bca2c5ef13a36302f697387d9ebd3`** (round8/integ
head). Host: Windows 11 Pro 10.0.26300, MSVC 14.51.36231 (VS 18 2026), CMake from `C:/Program Files/CMake`,
Qt 6.11.1 msvc2022_64. Collected 2026-12-09 about 17:15-17:30 EST while a gate on `06b90be17` was running.

## 1. Scope

Plan handle R8F05 (§6), §4.2 (what to count), §4.3 (OD-R8-10/15 audit record), §12.1(5) (census tool: extend
`mg_repo_check` with `test-census`). Phase 1. Entry: F01. Exit: pinned method, classifications and unknowns, actual
dependency trace, independently reviewed baseline; no optimizing a cosmetic count.

Acceptance references:
- **R8F05-AC01** LOC classification (physical/nonblank/noncomment; source/test/generated/vendor; unknown flagged).
- **R8F05-AC02** Test denominator (registrations vs cases vs assertions; duplicate label detected).
- **R8F05-AC03** Dynamic docs read (trace runtime-built paths; static search alone is not proof).
- **R8F05-AC04** Regex census (purpose, worst-case risk; no blanket delete quota).
- **R8F05-AC05** Restricted paths (bounded scan, never parent or forbidden symlink; holdout never walked).
- **R8F05-AC06** Dependency graph (high-fan-in header and runtime resource; unknown edge selects full gate).

## 2. Data collected now (registration lists only)

Files in `census/` next to this note (CSV, UTF-8, home and checkout paths replaced by `<home>`, `<src>`, `<build>`):

| File | Rows | Content |
|---|---|---|
| `test-census.csv` | 2008 (one per unique test name) | presence per configuration, labels, RUN_SERIAL, TIMEOUT, DISABLED, WILL_FAIL, PROCESSORS, RESOURCE_LOCK, fixtures setup/required/cleanup, DEPENDS, pass/fail/skip rules (incl. MG_SKIP_REASON), runner, runner program and its sources (from the CMake file API), Python use, command, registration backtrace (file:line chain), files named in command/env, timings from existing logs, timing status |
| `test-registrations.csv` | 8949 (test x configuration) | configuration, test, property fingerprint (sha256 of the reviewed property set, 12 hex), source of the row |
| `targets.csv` | 2177 | Release targets from the CMake file API: type, source count, translation units, source dir |

Method (reproducible, no build, no test run):
1. `cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja` and `... --preset windows-msvc` in the slot
   (configure only; file API query `codemodel-v2` added to the VS tree).
2. `ctest --preset agent-ninja-release --show-only=json-v1`, `ctest --test-dir build/windows-msvc-ninja -C Debug
   --show-only=json-v1`, `ctest --preset windows-msvc-release --show-only=json-v1`, `ctest --preset windows-msvc-debug
   --show-only=json-v1`. Raw JSON kept outside the repo (`C:/GIT/MidiGenesis-tmp/plan-g1-census/`, ~7 MB each).
3. Timings read only from existing files: the gate worktree's completed core run
   `gate/build/windows-msvc-core/Testing/Temporary/LastTest.log` (revision `3190b5597`, -j 24, one run, exact per-test
   "Test time"), the gate's Release `CTestCostData.txt` (CTest running average over N runs across many revisions, last
   written 2026-12-09 15:54 EST) and slot-2's Ninja `CTestCostData.txt` (agent runs, average). The in-progress gate log
   (`LastTest.log.tmpa67bf`, `06b90be17`) was not used. The candidate's exact per-test Release log is only in
   `.autonomy/evidence/MG-963/20261209T200610Z/`, which this agent may not touch.
4. A throwaway script in the agent's scratchpad joined the lists (not committed; the repo tool is §5).

### Configurations covered

| Configuration | Registrations | How |
|---|---|---|
| windows-msvc (VS 18) Release | 2007 | show-only JSON (matches the candidate gate's 2007 at `3190b5597`) |
| windows-msvc (VS 18) Debug | 2008 | show-only JSON |
| windows-msvc-ninja Release | 2006 | show-only JSON |
| windows-msvc-ninja Debug | 2007 | show-only JSON |
| windows-msvc-core Release | 921 | names and times from the gate core log at `3190b5597` only; properties not captured |

Not covered: `windows-msvc-core*` and `windows-msvc-ninja-core*` presets (brief: never the core presets; registration
lists need a core configure); `windows-msvc-vs2022*` and `windows-msvc-ci-ninja` (same CMake inputs, not configured to
save time; expected equal to the VS/Ninja lists, unverified); all `linux-*` and `macos-*` presets (cannot configure on
this host; need the Linux and macOS CI or hosts). The core test presets also exclude `^(governance|docs)\.` by filter.

## 3. Key findings

1. **Configuration differences are tiny but real.** `build.parallel_compile` exists only with the VS generator;
   `perf.tight_refused_unoptimized` exists only in Debug; `export.musicxml_xsd` and `mcp.export_musicxml_xsd` were
   DISABLED in the core gate run. All 2008 property fingerprints are identical across the four configured lists.
2. **`--show-only=json-v1` omits `command` when the executable is not built.** 1326 of 2007 VS entries have no command
   (the slot's VS tree is unbuilt); the Ninja Release tree had stale built binaries, so all its commands resolved.
   The census tool must not depend on built binaries for the command: read `CTestTestfile.cmake` or fall back to the
   file API, and flag "command unresolved" rather than drop the row.
3. **Runner programs map to sources without a build.** Every `mg_test_program` is an OBJECT library named after the
   program (`tests/cmake/MidiGenesisTestRunners.cmake:28-36`), so `mg_core_tests <program>` resolves to its sources
   through the file API: 1223 tests mapped, 2 programs not found, 83 tests name no test-side source (mostly direct
   `midigenesis.exe` calls whose subject is the product binary).
4. **Runners and harnesses.** mg_core_tests 719 tests, `cmake -P` scripts 559, mg_qt_tests 298, mg_studio_tests 206,
   `python.exe` 111 direct, midigenesis.exe 83, 12 `cmake.exe -E`. 282 tests name Python or a `.py` file somewhere in
   command or environment; `cmake -P` scripts may start Python internally, which only a trace can show (AC03).
5. **Labels are sparse.** Only 409 of 2008 tests have LABELS (governance 178, research 145, evidence 60, ledger_cpp
   23, windows_only 19). The name prefix (core 514, cli 300, governance 299, research 153, evidence 60, docs 48 ...;
   ~490 Qt tests have bare `test_*` names) is the de facto taxonomy. F27's path-to-label selection needs labels first.
6. **Serial and long tests.** 159 RUN_SERIAL (gate cost-avg sum 2348 s of 19181 s total), 60 with PROCESSORS, 35 with
   RESOURCE_LOCK (most are temp_leak pairs), 58 fixture setups, 37 WILL_FAIL, 86 with TIMEOUT >= 1800 s, 859 on the
   preset default 600 s. Slowest by gate cost average: research.r7_equiv_e15 1002 s, research.r7_runner_slim 583 s
   (serial), research.r6_e15_entry_1..4 and research.r6_e15 542-570 s each, research.r7_equiv_e08 431 s (serial),
   governance.r6_journal_kill_points 357 s, cli.r6_studio_client_cli_parity 306 s (serial). Sum by prefix:
   research ~10016 s, governance ~4520 s, cli ~1909 s, evidence ~1002 s, core ~628 s. These are summed averages, not
   wall or critical path; the core run measured 4378 test-s (sum) against a 423.6 s step wall.
7. **Docs as test inputs.** 30 tests name a `docs/` path in their command or environment; none names `specs/`.
   Runtime-built paths are not visible statically (AC03 needs a trace).
8. **Duplicate helpers already in repo_check.** `argValue`, `testJson`, `runCase` and a CTest JSON reader exist in both
   `tools/repo_check/checks/windows_only_labels.cpp:22,36,137,163` and `tools/repo_check/checks/test_honesty.cpp:25,37,
   177,195`. test-census should move one CTest-JSON reader into `helpers/` instead of a third copy.
9. **Build graph.** Release file API: 2177 targets: 1133 OBJECT libraries (test programs, 1143 TUs), 984 UTILITY
   targets that are Qt autogen helpers (492 `_autogen` + 492 `_autogen_timestamp_deps`), 34 executables, 19 static
   and 5 shared libraries; 2225 TUs total (mg_core 484, mg_gui 138, mg_evidence_lib 108, mg_repo_check 107,
   mg_studio_cli 55). VS generate took 41.8 s against 7.9 s for Ninja here; the autogen helpers are a likely cause
   (hand to F27, unmeasured).
10. **Tracked files** (`git ls-files`, physical lines, not yet the AC01 rule): 21850 files; specs 10637 files in 1143
    folders; tests 6416; docs 2841; src 942; include 502; tools 341. C++ physical lines: src 262802 (925 files),
    tests 325788 (1318), tools 124102 (333), include 44665 (502). Python: 272 files, 74501 lines (tests/r6 130,
    docs/lab 74, scripts/experiments 53, .specify 6). Markdown 11081. CMake files 644.
11. **No coverage tooling exists** in cmake/ or the root CMakeLists (no coverage or sanitizer option). Mutation support
    exists (`tests/harness/mutation_driver.cmake`, MG-966). F06's coverage baseline needs a new opt-in path.
12. **Plan vs brief location.** §12.1(5) puts census TSV under the gitignored `.autonomy/evidence/round8/census/`; this
    brief puts the seed CSV under `planning/census/`. See open question 1.

## 4. Proposed design: `mg_repo_check test-census`

`test-census` does not exist today (no match for `test-census`/`test_census` in tools, tests or cmake).

- New `tools/repo_check/checks/test_census.cpp`, registered with `MG_REPO_CHECK(test_census, "test-census", ...)`;
  shared `helpers/ctest_json.cpp` (reader moved from windows_only_labels/test_honesty, both switched to it in the same
  change with their self-tests unchanged).
- Inputs (all files, no process start in the check itself): one or more `--list <config>=<ctest-json>`, optional
  `--codemodel <reply dir>`, `--timing <config>=<LastTest.log|CTestCostData.txt>` (kind detected and recorded),
  `--previous <census.tsv>` for re-review, `--revision <sha>`. A small CMake driver
  (`tests/governance/r8/test_census.cmake`) writes the lists with `ctest --show-only=json-v1` per configuration,
  like `tests/governance/r7/windows_only_labels_test.cmake` does today.
- Output: one TSV row per test x configuration with the columns of OD-R8-10 (§4.3): revision, config, platform, name,
  registration file:line chain, command (or `unresolved`), properties, fixtures/locks/serial/processors/timeout,
  runner program and sources, files named, timing value + kind + source + revision or `unknown`, Python use,
  plus empty review columns (assertion ids, subject, consumers, safety/mutation group, disposition, replacement,
  qualification trigger, last proof, reviewer 1, reviewer 2, reason). A per-config summary: counts, unknowns, digest of
  the sorted row keys.
- Re-review: with `--previous`, rows whose fingerprint changed lose their sign-off and are listed; added, removed and
  renamed registrations are reported against the pinned inventory (OD-R8-15).
- Refusals: duplicate test name in one list, a list from another revision, a row without a timing kind, a review row
  with a disposition but no reviewer (and no second reviewer when changed/critical/uncertain, Q-R8-2).
- Self-tests (planted, AC02): parameterized test with several assertions counted as one registration; duplicate label;
  command missing; config-only test; changed fingerprint drops sign-off; core list filtered by preset.
- No default membership change, no relabel, no family sign-off in the tool.

Other F05 pieces (same feature group, later ids if split): LOC counter (AC01, `mg_repo_check loc-census` with
comment/blank rules and a vendor/generated path table), regex census (AC04, scan for `std::regex`/CMake `MATCHES`
with a purpose table), dynamic docs-read trace (AC03, Process Monitor style trace is not portable: proposal is an
opt-in env var `MG_TRACE_READS=<file>` in the shared file-open helper, F08 seam), bounded root scan rules (AC05: fixed
roots, never follow reparse points, `out/r6-holdout` excluded by name before descent), dependency graph (AC06: file
API + compile_commands.json + `.d`/`/showIncludes`, compared with an observed rebuild on a fixture tree).

## 5. File ownership

F05 touches: `tools/repo_check/checks/test_census.cpp` (+ loc/regex census files), `tools/repo_check/helpers/ctest_json.cpp`
(new), `tools/repo_check/checks/windows_only_labels.cpp` and `test_honesty.cpp` (only to use the shared reader),
`tests/governance/r8/test_census*` (new), the census data folder. The four-digit chore also edits a few
`tools/repo_check/checks/*.cpp` id consumers (evaluation_protocol, keyboard_journey, provider_privacy, release_docs,
research_register, source_register, task_success): disjoint from these files. F27 owns `cmake/build_timing.cmake`
code and reads this census (agreed in `round8/plan-f27-f06` F27 note §7).

## 6. Predecessors

F01 (authority, ids, bind). Four-digit chore merged into round8/integ. Core and Linux/macOS lists need either the
lead's permission to configure core presets (configure only) or the gate/CI to export the lists as artifacts.

## 7. Independent oracle and tests

Hand-counted fixture trees for LOC; hand-written CTest JSON fixtures with expected row counts; the planted self-tests
above; a second reviewer reconciles completeness and digest of the whole census (§12.1(5)). Targeted tests only.

## 8. Risks

- Cost-average timings mislead: always carry timing kind and revision; exact Release times need the gate manifest.
- Census goes stale as branches merge: re-run with `--previous`, never edit rows by hand.
- Unknown/mixed rows keep current membership (OD-R8-15).

## 9. Open questions (recommended default)

1. Where does the reviewed census live? Default: tool output TSV in `.autonomy/evidence/round8/census/` as §12.1(5)
   says, plus a committed copy of the signed-off TSV next to the feature (data, not Markdown); this seed CSV is
   replaced, not maintained.
2. May agents configure (not build or test) the core presets to list registrations? Default: no; the gate's
   core-configure step exports `--show-only=json-v1` for the core tree (one line in cmake/gate.cmake, F27/lead).
3. Linux/macOS lists: default: add a `ctest --show-only=json-v1` artifact step to linux-ci and macos-ci.
4. Exact Release per-test times of the candidate: default: the lead exports them from the MG-963 gate manifest into
   the census inputs (read-only copy).
