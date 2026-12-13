# Design questions, risks and measurements of the planning notes of 9 December 2026

Before the features MG-1000 to MG-1110 were specified, each group of them had a planning note (9 December 2026, code read at
commit e2e2415c6 or near it). The designs went into the spec folders named below. This page keeps the parts of 23 notes that
the specs do not repeat in full: the questions with the default that was recommended, the risks, and what was measured on that
day. The text is the old text, word for word. Where a spec decides something else, the spec is right. Counts, line numbers and
times describe the code of that day, not today's. The full notes are in version control; the table
`specs/3459-mg-3459-docs-wave-2-pages/amendments/001-pages.tsv` gives the commit and each hash.

## F01 authority, ledger IDs and integration hygiene

Specs: [MG-1000](../../../../../specs/1000-mg-1000-mg-769-pass-record-check/spec.md), [MG-1001](../../../../../specs/1001-mg-1001-ledger-roundtrip-status-accounting/spec.md).

### Risks

- MG-769 state changes while F01 is planned: re-read ledger and tasks at bind.
- Constitution amendment is owner-only; F01 cannot pass AC04 without it. Mark blocked, keep the rest moving.
- `allowed-paths` lists drift from briefs: keep them in the spec, one per group.

### Open questions

1. Who owns AC01/AC05/AC06 (tools/ledger)? Default: the chore owner, as one follow-up after the chore merges.
2. Freeze-pass as a repo check or an mg_ledger refusal? Default: repo check (read-only, no tools/ledger edit).
3. Constitution version for Round 8: default 2.4.0 drafted in the F01 spec, applied by the lead on owner words.

## F02 reachable specification history and safe deletion

Specs: [MG-1003](../../../../../specs/1003-mg-1003-reachable-spec-history-read-api/spec.md), [MG-1086](../../../../../specs/1086-mg-1086-feature-lifecycle-specs-folder-deletion/spec.md).

### Risks

- Silent readers. `accessibility_claims` and `residual_python.cmake` pass or degrade without the folders instead of
  failing. They must be migrated or retired (F03) before deletion; the absent-specs test run must compare their
  outputs, not only exit codes.
- Future history rewrites. A rewrite (as on 2026-12-05) invalidates every `spec_record`. Mitigation: no rewrites
  (CLAUDE.md already forbids force pushes); if the owner ever authorizes one, citations are remapped by a recorded map
  in the same way as RP-187, and the audit must pass before and after.
- Round 1 honesty. 131 passed features will never have a reachable gated spec. The audit must say so in every run.
- Large ledger growth: about 993 records of ~250 bytes each, under 300 KB. Acceptable.
- Research `rp-*` folders: engineering cannot cite them in the research ledger. Deletion of `specs/rp-*` waits for a
  research disposition; the map marks them `rp` and blocks them until then.
- Generated reports: `feature-evidence.md` changes for every feature when links become text. One regeneration in the
  cleanup change, not 993 diffs over time.

### Open questions

1. Gated plus final record, or final only? Default: both for passed features (gated is implicit and free; final keeps
   amendments).
2. Who owns the reader migrations of §2.3 (tests and repo_check checks)? Default: F03 decides retire vs migrate per
   row; F02 supplies the read API and the absent-specs run that proves completeness.
3. Should `rp-*` research specs be in scope for the first deletion? Default: no. Map them, block them, hand the list
   to research through the PM.
4. Plan history (`plan_record`, archived plans): F02 or F43? Default: F02 builds the record and the reader change;
   F43 deletes the files.
5. Round 1 `final-gated-unavailable`: is a single owner acknowledgment wanted in the ledger notes? Default: yes, one
   note per feature written by the tool, quoting the measured fact; no state change.

## F03 governance retirement

Specs: [MG-1004](../../../../../specs/1004-mg-1004-disposition-table-every-governance-check/spec.md), [MG-1021](../../../../../specs/1021-mg-1021-doc-dependent-critical-checks-move/spec.md), [MG-1087](../../../../../specs/1087-mg-1087-retire-obsolete-checks-relabel/spec.md).

### Current facts

- Inventory source: the CTest files of `build/windows-msvc` (main checkout, configured 2026-12-08 15:45, near main
  07a97733e), read only.
  - 346 tests: 298 `governance.*` and 48 `docs.*`, run by 234 distinct checkers.
  - Runners: 229 `cmake -P`, of which 107 go through `cmake/RepoCheckDriver.cmake` to `mg_repo_check <check>`. Also 79
    `mg_core_tests <subcommand>`, 33 Python, 3 `mg_ledger` and 2 `mg_qt_tests`.
  - Each registration's file:line is in Appendix A. Lines marked "name first seen" were generated in a foreach or a
    helper.
- Main registration files:
  - tests/governance/CMakeLists.txt (839 lines; its header comment at lines 8-47 already maps older names to their
    native checks);
  - tests/repo_check/batches/*.cmake (r6-260 .. r6-293, mg-866-*, c11, c45, lead-2026-12-06);
  - tests/ledger_cpp/CMakeLists.txt, tests/r6/experiments.cmake, tests/r6/operator/**, tests/evidence/CMakeLists.txt
    and tests/oracles/CMakeLists.txt.
- `mg_repo_check` has 100 check sources under tools/repo_check/checks/. About 70 of them name `docs/`, `.md`, README,
  CLAUDE.md or `specs/` paths in string literals (grep count; reads were not traced). Doc reading is mostly in
  mg_repo_check checks, not in the mg_core_tests subcommands.
- Retirement precedent:
  - docs/lab/engineering/rounds/round6/retired-checks.md (MG-867) and retired-checks-mg869.md. Each retired name was
    run once on the base commit. Its output went to `.autonomy/evidence/MG-867/retired/`, with sha256, verdict,
    script blob and commit in a table.
  - `governance.r6_retired_checks_recorded` (`mg_repo_check retired-checks`) keeps that table, the outputs and the
    absence of the names in live files consistent. F03 reuses this pattern; it needs no new mechanism.
- Name coupling (a relabel is not free):
  - CMakePresets.json:437, 455, 535, 553, 621 filter on `^(governance|docs)\.`;
  - the gate and CLAUDE.md commands use the same regex;
  - `governance.r6_test_lists_per_area` (TL-009) treats a removed name as a lost test, so every rename or retirement
    must update the per-area lists in the same change;
  - ledger acceptance strings name tests (for example MG-970's `governance.r6_bundle_*` regex).
- Selection today is the targeted-test rule (CLAUDE.md cycle-time rule 2: feature regexes, gov/docs, touched-area
  tests). Nothing maps paths to labels by machine yet. That is the gap behind AC03 and AC04.

### Classification (346 tests)

| Class | Count | Meaning | Main families |
|---|---|---|---|
| Keep | 94 | Protects a product, safety, legal or test-honesty invariant | layering (qt_free_core, architecture, r7_evidence_no_qt); workspace store safety and oracles; offline/privacy/redaction; holdout seal and no-peek; independent oracles (oracle_*, stats/theory reference, test_oracle_allowlist); test honesty (test_honesty, test_lists_per_area, windows_only_labels, qt_tests_headless); build hygiene and portability; licence and distribution (sbom, distribution, qt_attribution); generated-file freshness; fixture and golden pins; CLI/GUI seam parity |
| Keep, relabel | 89 | Behaviour tests of the evidence tooling (bundle, journal, lineage, runner, release, reproduce, tables, stats, operator transcript and replay) filed under `governance.` | relabel to `evidence.*` in one change with the per-area lists, presets and ledger strings; no behaviour change |
| Owner decision | 37 | Process tooling (mg_ledger cases, owner review, premerge, merge order, spec frozen at gate, repath, gate workflow, build token, agent slots) | keep while the ledger, Spec Kit specs and slot process exist; F43 wants no active specs on the merge candidate, so spec_frozen, repath and the ledger reports need a decision |
| Replace | 62 | Doc-dependent checks. Some guard a real invariant (offline offer policy, privacy guide facts, release readiness, threat model, MGL grammar reference, CLI cookbook commands); most check prose | for each: name the invariant, move it to typed data or a product test (AC02), move command/link checks to the F44 docs check, retire the prose police |
| Retire after X06 | 64 | Round 3-5 guide/research/handoff police, Round 7 migration police (Python-oracle parity, thin wrappers, residual Python, equivalence report) and R6 registered-experiment freezes and the paper pipeline | retire with a recorded last verdict once their subject is gone (X06 closeout, Round 8 removal of the Python) |

The class of each test is in [governance-classes.tsv](../../../../../specs/1087-mg-1087-retire-obsolete-checks-relabel/governance-classes.tsv), a first assignment for QA review, not a
final disposition.

By prefix: `governance.*` is 91 keep, 89 keep-relabel, 37 owner, 44 replace and 37 retire. `docs.*` is 3 keep, 18 replace
and 27 retire. No `docs.*` test survives F43 as a docs-tree check unless F44 takes it over.

### Risks

- Renames break the gate and preset regexes, the ledger acceptance strings and TL-009 at once. Do them in one change
  and gate it alone.
- Doc checks that hide a real invariant (offline default, consent, licences) could be retired as prose by mistake.
  The disposition row must name the invariant, and QA reviews each "retire" with a protected-invariant column.
- Freeze, holdout and paper checks guard runs of record. Retire them only after the X06 closeout and the owner's go.
- Process tests depend on the round model (ledger, specs). F43 wanting no active specs conflicts with spec_frozen and
  repath until the owner decides the ledger's future.

### Open questions

1. Do the 37 process-tooling tests stay? Default: keep through Round 8 (the ledger and gates still run). Decide at
   X06 together with F43's "no active specs" rule.
2. Relabel 89 evidence-tool tests now or after the Python removal? Default: after F27/F35, in the same window as the
   Python-oracle retirements, so the regexes change once.
3. Where does the disposition table live? Default: tests/governance/dispositions.json (machine data, outside the F43
   doc count).
4. Holdout and no-peek checks: default keep until the owner retires the R6 holdout after the X06 closeout.

## F05 whole-repo census and `mg_repo_check test-census`

Specs: [MG-1005](../../../../../specs/1005-mg-1005-mg-repo-check-test-census/spec.md), [MG-1006](../../../../../specs/1006-mg-1006-loc-classification-docs-read-trace/spec.md).

### Data collected now (registration lists only)

(The three files left the tree on 2026-12-12; `git show 873e03360:docs/lab/engineering/rounds/round8/planning/census/<file>` prints
one. `mg_repo_check test-census` makes a new list of today's tests.)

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

#### Configurations covered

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

### Key findings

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

### Risks

- Cost-average timings mislead: always carry timing kind and revision; exact Release times need the gate manifest.
- Census goes stale as branches merge: re-run with `--previous`, never edit rows by hand.
- Unknown/mixed rows keep current membership (OD-R8-15).

### Open questions

1. Where does the reviewed census live? Default: tool output TSV in `.autonomy/evidence/round8/census/` as §12.1(5)
   says, plus a committed copy of the signed-off TSV next to the feature (data, not Markdown); this seed CSV is
   replaced, not maintained.
2. May agents configure (not build or test) the core presets to list registrations? Default: no; the gate's
   core-configure step exports `--show-only=json-v1` for the core tree (one line in cmake/gate.cmake, F27/lead).
3. Linux/macOS lists: default: add a `ctest --show-only=json-v1` artifact step to linux-ci and macos-ci.
4. Exact Release per-test times of the candidate: default: the lead exports them from the MG-963 gate manifest into
   the census inputs (read-only copy).

## F06 engineering and musical baseline

Specs: [MG-1009](../../../../../specs/1009-mg-1009-repeatable-baseline-timing-hygiene-coverage/spec.md), [MG-1010](../../../../../specs/1010-mg-1010-musical-daw-cost-baselines/spec.md).

### Current facts

- **Timing tool exists.** `cmake/build_timing.cmake:1-15` (MG-639/MG-864) times configure, clean, no-op and
  incremental builds and one preset's ctest in a fresh binary folder; `PRESET` accepts only `windows-msvc` or
  `windows-msvc-core`; it no longer records CPU load or concurrent compilers. F27 owns its code (F27 note on
  `round8/plan-f27-f06` §4 P9, §7); F06 runs it.
- **Existing gate step times (gate logs in `.claude/worktrees/`, all -j 24, incremental gate trees, contended):**

  | Gate log | Revision | configure | build-release | test-release | core configure | core build | core test |
  |---|---|---|---|---|---|---|---|
  | gate-candidate.log | d477a5040 | 39.2 | 56.9 | 2256.6 | 6.6 | 30.1 | 379.3 |
  | gate-candidate2.log | 3190b5597 | 30.2 | 62.9 | 2788.2 | 3.7 | 14.4 | 423.6 |
  | gate-cand-b24c1713e.log | b24c1713e | 15.4 | 39.2 | 3335.2 | 4.2 | 18.9 | 542.5 |
  | gate-big-7f7f389af.log | 7f7f389af | 16.7 | 51.8 | 1766.4 | 4.0 | 48.0 | 611.8 |

  The same suite size swings 1766-3335 s across revisions and load. These are not baseline samples (other work ran;
  test sets differ). The master plan's 2257 s (§4.3) is the d477a5040 run; the exact candidate `3190b5597` took 2788 s.
- Per-test times: see the F05 census (`census/test-census.csv`): exact single-run core times at `3190b5597`, Release
  only as CTest running averages. The exact candidate Release log is in `.autonomy/evidence/MG-963/20261209T200610Z/`.
- **Coverage:** no coverage or sanitizer option in `cmake/` or the root CMakeLists. **Mutation:** `tests/harness/
  mutation_driver.cmake` (MG-966) runs baseline/mutation case files for converted tests.
- **Determinism inputs:** `examples/` holds `acoustic_sketches.json`, `electronic_set.json`, `seed_sweep.json`;
  `tests/fixtures/` holds campaign/catalog fixtures. The MIDI-for-Ableton plan
  (`docs/lab/engineering/rounds/round6/midi-for-ableton-plan.md`) defines five original briefs (lo-fi F 74, pop C 112,
  R&B Eb 80, rock E 120, trap C# minor 140, all 4/4); its outputs are unverified.
- **DAW:** `docs/lab/reference/guides/daw-compatibility.md:13,16`: REAPER 7.86/x64 portable import passed twice
  (2026-12-01) on SMF export version 2; Ableton Live 12.4.16 automated attempt not completed. Version 3 export
  (RP-178) is current and not REAPER-qualified. Launchers: `cmake/owner/reaper_import.cmake`,
  `cmake/owner/ableton_import.cmake`; comparer: `tools/repo_check/checks/daw_reports.cpp` with the independent SMF
  reader `tests/oracles/fileformat/smf.cpp`.
- **Independent MIDI reader** already exists (`tests/oracles/fileformat/smf.cpp`, used by daw_reports, never mg_core's
  reader). AC01/AC04 should reuse it.
- **Cost:** live limits in `tests/tools/real_validation.h` (research 500, engineering 400, reserve 100 in the RC1
  $1000 ring); `--cap` is cumulative (master plan §1.3). AC06 reads closeout summaries only after X06.

### Risks

- No quiet window before Dec 12 23:59 EST: timing samples slip; the rest (repeatability, musical diagnostics, mutation
  denominator) needs only small targeted runs through the token and can go first.
- Gate logs look like a baseline but are contended: never cite them as samples.
- SMF export version 3 is not DAW-qualified: the DAW baseline must state the version.

### Open questions

1. Where do baseline samples live? Default: raw manifests in `.autonomy/evidence/round8/baseline/` (gitignored,
   per §12.1(5) style) plus a committed summary TSV with sha256 of each raw file.
2. Coverage tool on Windows: default an opt-in `MIDIGENESIS_COVERAGE` option with clang-cl `--coverage` on the Ninja
   preset, Linux gcov in CI as the second source; never in the default gate. Needs owner OK for any new tool install
   (none is downloaded by the build).
3. Which briefs are the dev panel? Default: the five MIDI-for-Ableton brief texts, pop first; the nine-brief panel of
   §7.0 replaces them once allocated.
4. Split F06 into timing (with F27) and musical/DAW baseline? Default: yes, two features in G1 (see the G1 grouping).

## F07 canonical resources and docs-independent execution

Specs: [MG-1018](../../../../../specs/1018-mg-1018-canonical-resources-tree/spec.md), [MG-1019](../../../../../specs/1019-mg-1019-mgl-diagnostics-registry-moved-resources/spec.md), [MG-1020](../../../../../specs/1020-mg-1020-move-lua-ableton-host-scripts/spec.md), [MG-1022](../../../../../specs/1022-mg-1022-explicit-research-inputs-remove-implicit/spec.md).

### Risks

- Embedded bytes change by accident (line endings on checkout): keep `.gitattributes` binary/eol rules for
  `resources/**`; the digest test catches it.
- Evidence build record: the configure-input list changes; old records must still validate (path list is per record).
- Moving `docs/mgl/grammar/diagnostics.json` touches its freshness writer and the corpus taxonomy default; the
  generated docs copy may be wanted by users until F43.
- Research command lines in old run logs name the docs defaults; historical replay must use the explicit flag or
  the exact historical release.
- `src/CMakeLists.txt` is shared with F09: one writer at a time.

### Open questions

1. Prompts as data files in resources/ (AC03 wording "move") or kept as C++ text? Default: keep in C++, since they are
   already not in docs; AC03 becomes a parity proof. Moving them adds a loader with no user gain.
2. docs/licenses (install inputs): move to resources/licenses? Default: move, because packaging is execution and AC04
   covers configure/install; legal text bytes unchanged.
3. Generated docs views (grammar, metric pages, command catalog): keep writing into docs until F43? Default: yes, as
   optional generated output (33B); the product never reads them.
4. Research `studio` commands with docs defaults: break the default (usage error) or keep a deprecation warning for one
   release? Default: usage error now; these are internal research commands and runs of record use the frozen build.
5. Docs-absence trace method on Windows: file-open tracing (ETW/Process Monitor) is heavy. Default: delete `docs/`
   in a temp copy and run the paths (failure = dependency), plus the planted-read negative.

## F08 small shared utilities and explicit errors

Specs: [MG-1023](../../../../../specs/1023-mg-1023-explicit-error-convention-exit-code/spec.md), [MG-1024](../../../../../specs/1024-mg-1024-json-precision-utf8/spec.md), [MG-1025](../../../../../specs/1025-mg-1025-one-durable-atomic-writer-read/spec.md), [MG-1026](../../../../../specs/1026-mg-1026-hash-helpers/spec.md), [MG-1027](../../../../../specs/1027-mg-1027-runbounded-mg-platform/spec.md).

### Risks

- Output drift: generic vs native path spelling, Python float spelling, FNV basis, CRLF handling. Mitigation: keep
  distinct named variants; golden tests before and after each caller move.
- Durability flush slows saves; measure only in a released window (no timing in the paid window).
- mg_ledger link change must not break the lead's in-flight ledger chore: wait for it to merge.
- Exception-to-Result changes in tools alter exit codes; keep each tool's boundary mapping and test exit codes.
- Scope creep into 159 test helpers and 68 lowercase copies: product and tools only; tests go to F24.

### Open questions

1. Where shared helpers live so mg_ledger can use them: extend mg_platform, or a new `mg_util` library? Default:
   extend mg_platform (no new target; it is already Qt-free and linked by mg_ledger).
2. fsync/FlushFileBuffers in every atomic write (slower) or only for project/ledger/evidence files? Default: always;
   the files are small and AC02 asks for intact replacement.
3. AC01 refusals change behavior for out-of-range ints and invalid UTF-8 (today accepted). Treat as approved defect
   fixes under 4A? Default: yes, list them as explicit intentional changes in the spec for PM approval.
4. repo_check exit codes (1 = defects) differ from studio's table: unify? Default: no; document it, because CTest
   relies on the current meaning.
5. Migrate the ~22 copied `{code,message}` error structs now? Default: no; only when F09 touches those headers.

## F10 bounded parsers and privacy

Specs: [MG-1031](../../../../../specs/1031-mg-1031-boundary-secret-scanner-replacing-regex/spec.md), [MG-1032](../../../../../specs/1032-mg-1032-simple-id-checks-without-regex/spec.md), [MG-1080](../../../../../specs/1080-mg-1080-payload-minimisation-leak-checks-through/spec.md).

### Risks

- Rule for the one pattern table (from the design part of the note): any intended difference between the patterns is a
  reviewed decision recorded in the feature, not an accident; widening redaction is allowed, narrowing it needs explicit
  approval.
- Redaction is a privacy guard. Any narrowing is a defect. The parity test plus leak tests must pass before the old
  regex passes are removed, and the old code stays until a full gate on the integration branch.
- Real secret material must never appear in fixtures; use obviously fake values (for example `sk-ant-FAKE...`).
- Behavior on non-UTF-8 bytes must be defined (treat as opaque, never as separators that split a token).
- Changing placeholder text or counts would change audit records and goldens; keep them byte-identical.

### Open questions

1. Input cap for redaction? Default: 4 MiB, above that the text is withheld whole (today's POSIX bound is 1 MiB of
   regex text; the linear scanner can afford more). Owner/security reviewer confirms.
2. Unify `credentials.cpp` (Qt) with the core scanner? Default: yes, Qt code calls the Qt-free scanner through a
   QString adapter.
3. Keep regex in critique heuristics? Default: yes, with a length cap and inventory rows; rewriting natural-language
   heuristics as scanners is not simpler.

## F11 independent SMF contract and producer export pack

Specs: [MG-1037](../../../../../specs/1037-mg-1037-smf-oracle-contract-byte-fixtures/spec.md), [MG-1038](../../../../../specs/1038-mg-1038-smf-product-oracle-overlap-compare/spec.md), [MG-1039](../../../../../specs/1039-mg-1039-odd-meter-tempo-map-common/spec.md), [MG-1040](../../../../../specs/1040-mg-1040-section-clips-export-pack/spec.md), [MG-1041](../../../../../specs/1041-mg-1041-bundle-staging-replace-consent-repeat/spec.md).

### Risks

- Any SMF byte change needs a new export version and approval (plan §3.5); clips must not change existing stem bytes.
- Bundle overwrite fix changes user-visible behavior; old users relied on silent replacement.
- The oracle is also compiled into mg_repo_check (daw_reports.cpp:30-31, tools/repo_check/CMakeLists.txt:46);
  oracle API changes must keep that consumer building (F08 plans to cut the sha256 part of that link).
- Parity test `governance.r6_oracle_smf_parity` pins reason texts; adding offsets must keep the old text as a prefix.

### Open questions

1. Import of a file with a missing note-off: refuse or close at track end with a report? Default: close at the last
   event tick of the track and report (`midi.open_note_closed`); refusing loses user material.
2. Keep two pack writers (bundle and production folder)? Default: keep both for now; the production folder is the
   producer pack; the bundle gets only the file-safety fix; merging them is F43/F41 scope.
3. Initial program change on melodic tracks: is the stored track program "solicited"? Default: yes when the user or
   recipe set it; add a per-export option "no program changes" for producers using their own instruments.
4. Clip crossing-note default: cut at the clip end (report) or carry full length? Default: cut and report, so loops
   repeat cleanly; manifest keeps the full intended length.
5. Bundle overwrite: ask (GUI) and refuse (CLI without `--replace`)? Default: yes.

## F13 actual-note intent and actionable inspector (with the F21 alias)

Specs: [MG-1054](../../../../../specs/1054-mg-1054-finding-type-location-format-actual/spec.md), [MG-1055](../../../../../specs/1055-mg-1055-inspector-findings/spec.md), [MG-1057](../../../../../specs/1057-mg-1057-repair-inside-protected-scope-refused/spec.md), [MG-1058](../../../../../specs/1058-mg-1058-metric-relations-accent-alignment-fix/spec.md).

### Risks

- Sixth finding type. Mitigation: it replaces none by force but is the only one the inspector and new checks use;
  adapters cover the others; no new metric framework.
- Changing the old `key` item would move historical adherence numbers; keep it, add the new finding (Q2).
- Relation table edits collide with the E41 freeze; mitigated by post-window timing and a version bump.

### Open questions

- Q1 Metric relations owner: **F13 (product analysis); F31 owns the E41 entry disposition.**
- Q2 Fix the existing `key` item's metadata comparison in place? **No: add `key.metadata_only` beside it**; revisit at
  F41 with research, since adherence numbers appear in recorded evidence.
- Q3 Old adherence `score`: **keep in JSON, not shown by the inspector**; removal needs a consumer map (F24/F31).
- Q4 accent_alignment: **fix the relation (known-change toward 0.5), keep the metric id and formula**.
- Q5 Confidence field: **keep, defined as evidence strength (1 for exact checks)**, never a quality value.

## F14 scoped regeneration, locks and transactional safety

Specs: [MG-1059](../../../../../specs/1059-mg-1059-scoped-regeneration-locks-crossing-notes/spec.md), [MG-1060](../../../../../specs/1060-mg-1060-reject-undo-restore-exact-old/spec.md).

### Risks

- Behavior change in generated notes (overlap rule) touches historic determinism; needs the separately approved
  behavior spec the plan asks for, and parity proof where no collision exists.
- Surfacing reports in the UI overlaps F23's work; keep it to one status line until F23.
- Region-lock reading inside the function could refuse edits the commit path used to accept with a different message;
  test both paths give consistent codes.

### Open questions

- Q1 Same-pitch collision with a protected note: **shorten the fresh note, else drop it; never touch protected notes**;
  alternative: refuse the whole regen (too strict for dense parts).
- Q2 Unknown stored engine: **keep role default, report it** (announced, like MG-636); Retired: **refuse**.
- Q3 Atomic direct function: **yes, internal copy and write-back**; cost is one track copy per call.
- Q4 Whole-bar widening in the UI: **keep, but show the widened scope** before generation.
- Q5 Region locks in the function: **honor them (protected), refuse fully covered tracks**; commit check stays.

## F15 context-aware regional regeneration

Specs: [MG-1061](../../../../../specs/1061-mg-1061-read-only-regioncontext-harmonic-rhythm/spec.md), [MG-1062](../../../../../specs/1062-mg-1062-motif-continuity-constraint-conflict-fair/spec.md).

### Risks

- Context arm hides a quality claim; mitigated by B as default and F46 decisions per use case.
- Coupling to frozen seam instruments; mitigated by never calling them.

### Open questions

- Q1 Window: **4 beats each side, configurable 1..8**.
- Q2 API shape: **overload `regenerateRegion(c, spec, const RegionContext&)`**, B path untouched.
- Q3 Context for drums: **rhythm guide only from a declared role**; no implicit role choice.

## F16 motif identity and phrase development

Specs: [MG-1070](../../../../../specs/1070-mg-1070-motif-identity-hook-answer-rhythmic/spec.md), [MG-1071](../../../../../specs/1071-mg-1071-imported-motif-audition-mgl-fold/spec.md).

### Risks

- Three motif representations: F16 adds only a converter, no fourth type.
- Changing MGL folding would move historical hashes: kept opt-in.

### Open questions

- Q1 Fold policy: **refuse by default when a hard range is declared; fold with a per-note report when allowed**.
- Q2 Chromatic source notes: **carry the chromatic offset like developStatement**, refuse only for relations that
  need pure degrees.
- Q3 Relation set v1: **TransposedAnswer, RhythmVariation, AlternateEnding** (pop needs); augmentation/diminution and
  sequence after POP-06.

## F17 loop-to-song and coordinated arrangement

Specs: [MG-1066](../../../../../specs/1066-mg-1066-eight-bar-source-song/spec.md), [MG-1067](../../../../../specs/1067-mg-1067-odd-meter-long-form-song/spec.md).

### Risks

- Extraction from composeSong could shift RNG substreams: digest parity for all profiles before any F17 behavior.
- Hook copied too literally -> repeat-only feel: that is what AC06 measures, not something to tune blind.
- Shared-file collisions with F18: strict write order above.

### Open questions

- Q1 Where the operation lives: **`src/arrange/` (proposal producer)**, not inside composeSong.
- Q2 Result storage: **draft Alternative branch via template_alternative storage**; no direct main change.
- Q3 Default transitions: **one `tr_drum_fill` before chorus and `tr_motif_pickup` before return**, others opt-in.
- Q4 Odd meter: **after POP-06 only** (scope guard), refused cleanly before then.

## F18 groove, articulation and expressive role interaction

Specs: [MG-1063](../../../../../specs/1063-mg-1063-rhythm-guide-swing-accents/spec.md), [MG-1064](../../../../../specs/1064-mg-1064-dynamics-curve-articulation/spec.md), [MG-1065](../../../../../specs/1065-mg-1065-seven-eight-additive-meter/spec.md).

### Risks

- Changing `StrategyInput` touches every generator build; mitigated by the default-empty field and full fingerprint test.
- Humanize/orchestrate exemptions change output only in coordinated mode; any leak into the default path is caught by
  the profile digests.
- "Locked to kicks" can sound stiff; that is a listening question for DEV-X1, not a claim.

### Open questions

- Q1 Seam: **A, optional owned field on StrategyInput**, confirm with the caller audit.
- Q2 Coordinated flag location: **`ComposeRequest::coordinated`, set by an F19 recipe**; no new CLI switch before POP-06.
- Q3 Humanize for locked bass notes: **no timing offset, velocity/gate humanize kept**. Alternative: copy the kick's
  offset (drums are not humanized today, so equal results).
- Q4 Strategy id: **`bi_kick_lock`** (new id, never re-using an existing one).
- Q5 Kick mapping: **GM 35 and 36 only**, explicit in the guide; other drum maps refused until tested.

## F19 curated first-song recipes and strategy lifecycle (initial interface)

Specs: [MG-1068](../../../../../specs/1068-mg-1068-recipes-interface-validation-cli-mcp/spec.md), [MG-1069](../../../../../specs/1069-mg-1069-recipe-lifecycle-promotion/spec.md).

### Risks

- Recipe becomes a second preset system. Mitigation: recipe = pinned subset over `GenrePreset` + `ComposeRequest`,
  no new generation code; base profile still supplies grammar, groove and humanize.
- Count-driven retirement. Mitigation: no API deletes; retirement only through a status row with reason, replacement
  and a reviewed caller map (AC05).
- Golden churn in CLI reference/MCP catalog counts. Mitigation: update in the same feature, named in tasks.
- Promotion data drifting from evidence. Mitigation: evidenceRef + buildRef + version staleness check.

### Open questions

- Q1 Where recipe and status data live: **compiled-in C++ table in mg_core for v1** (like genre_profiles.cpp, no I/O,
  Qt-free), with `recipeJson` so F46 and F07 can later load a canonical resource file. Alternative: JSON resource now.
- Q2 Where Promotion records live: **F46 writes decision records; a reviewed compiled-in promotions table is updated by
  a normal commit** (no runtime write into the product). Alternative: product reads F46 output at runtime (rejected:
  couples product to research output folders).
- Q3 Per-role range/instrument in ComposeRequest: **defer to the richer slice**, validate only in v1.
- Q4 Stored strategy version: projects store only the id today. **Do not add a version field to .mgproj in v1**; the
  manifest already stores catalog sha256. Add `engineVersion` to Track only if a version-2 change with migration appears.
- Q5 Should edit.cpp:144 refuse or report? **Report the substitution in RegenReport and the UI (announced, like MG-636)
  when the caller gave no strategy; refuse when the stored id is Retired.** Owned by F14; needs a behavior spec.
- Q6 Pad role in the pop recipe: **leave it out of v1** (plan starts with four roles; optional pad only if it adds value).

## F24 test taxonomy, consolidation and minimal fixtures

Specs: [MG-1007](../../../../../specs/1007-mg-1007-capability-catalog-tsv-per-preset/spec.md), [MG-1033](../../../../../specs/1033-mg-1033-capability-layout-moves-tests/spec.md), [MG-1034](../../../../../specs/1034-mg-1034-test-parameterization-per-test-temp/spec.md).

### Risks

- Moving files breaks hidden consumers (governance path checks, repath registration list, manifests). Mitigation:
  catalog consumer column + planted stale path; never touch tools/ledger/repath.cpp registration paths.
- Parameterization hides cases. Mitigation: per-case ids and counts.
- Fixture shrink loses a behavior. Mitigation: mutation-group check before prune.
- Work overlaps F27 audit. Mitigation: one shared catalog TSV, F24 fills behavior columns, F27 fills tier and
  timing columns.

### Open questions

1. Catalog location and format: default one TSV per preset/platform beside the census output on the census branch
   path agreed with slot-2.
2. Should CTest names change when files move by capability? Default no during moves; renames as a later mapped step.
3. Coverage tool on Windows: default Linux gcov/llvm-cov for branch coverage of the Qt-free core, Windows only for
   Windows-only code; disclosed as such.
4. Packed archives after shrink: default keep in history only (named commit + sha256), no archive folder, per the
   no-archives owner rule.

## F27 speed-first build graph, CI, test tiers and feedback performance

Specs: [MG-1008](../../../../../specs/1008-mg-1008-build-timing-tooling/spec.md), [MG-1011](../../../../../specs/1011-mg-1011-ci-signal-concurrency-cancel-policy/spec.md), [MG-1012](../../../../../specs/1012-mg-1012-byte-equal-release-folder-manifest/spec.md), [MG-1013](../../../../../specs/1013-mg-1013-tools-tests-research-tools-build/spec.md), [MG-1014](../../../../../specs/1014-mg-1014-test-tiers/spec.md), [MG-1036](../../../../../specs/1036-mg-1036-dependency-aware-test-selection/spec.md), [MG-1081](../../../../../specs/1081-mg-1081-paid-program-split/spec.md).

### CI facts (read-only `gh run list/view`, 2026-12-09)

- windows-ci (.github/workflows/windows-ci.yml): build-release (timeout 120), build-debug, 8 test shards
  (:151-161, timeout-minutes 60, `ctest -j 4 --timeout 900` at :240), test-summary. Shards are balanced from the
  last CTestCostData (:199-232).
- Supersession: concurrency cancel-in-progress (:34-36). Of the last 100 windows-ci runs: 81 cancelled, 10 failed,
  9 succeeded. Most cancellations are newer pushes to main, not test failures (e.g. run 48357246592: four shards
  cancelled at 17:39 when 88f7998 was superseded). paths-ignore (:15-25) skips docs/lab, specs/rp-*, *.md and
  .autonomy, but not specs/ of MG features.
- Runner queueing: windows-ci run 48393647012 (candidate 3190b5597): shards 1-3 and 6-8 started 20:16 right after
  the build; shards 4 and 5 started 21:18, one hour later, so the run took 95 min although each shard took 16-22 min.
- Shard 1 h limit: the brief reports shards hitting the 60-minute job limit on core.redaction_long_input.
  Registration tests/orchestration/CMakeLists.txt:93-94 (TIMEOUT 600). The source comment
  tests/core_standalone/redaction_long_input_check.cpp:68-74 records that the MSVC std::regex engine has no size
  bound, that the 200,000-character case already took 150 s on windows-ci, and that the 1.2 M case went past 600 s.
  So one slow test can use most of a shard's budget.
- macOS (.github/workflows/macos-ci.yml): 3 compile shards (:60-67, timeout 28) that only warm the cache, then core
  (timeout 28) and qt (timeout 120, :245 notes 65 min of tests). Runs 48393646856 and 48364272089: compile shard
  1/3 was cancelled after 15 min both times (started 25-30 min after the others, runner capacity), the core and qt
  jobs passed, and the run still concluded `failure`. A cancelled cache-warming shard turns the run red.
- linux-ci: build-release timeout 150 (cold 83-86 min, :39), 8 test shards at 60 min.

### Risks

- Speed by missing coverage: blocked by the audit rule and membership manifests.
- sccache cross-slot cache poisoning or stale hits: Ninja depfiles, cache keyed on full command line; verify with a
  planted header change.
- CI changes that hide failures (non-blocking shards): only cache-warming jobs become non-blocking; test jobs stay
  blocking.
- Undocumented MSVC flag drift: test fails loudly and the fixed-root approach still holds.

### Open questions

Answered by the lead 2026-12-09 (recorded here):
1. T017 binaries: mg_evidence, mg_evidence_poll, mg_qt_tests, mg_repo_check, midigenesis, midigenesis_studio_core,
   midigenesis_ws and midigenesis_ws_mcp; only mg_evidence_poll matched. Localise on a new pair of dev
   rebuilds after the paid window; never read out/r6-evidence.
2. Fixed build root: only for the post-X06 study build, never the RC1 record. Agreed.
3. Push cadence: owner decision; recommendation stays "keep cancel-in-progress, macOS warm shards non-blocking,
   manual full CI on demand for record commits".
4. build_timing.cmake: F27 owns the code, F06 runs it. Agreed.
5. Repro item: named by its AC id R8F27-AC07; the PM confirms the id at allocation.
6. F24 catalog beside the census output, path agreed with slot-2. Agreed.

Still open:
7. Gate family switch to Ninja+sccache: default after one VS batch gate passes with Ninja merged (existing rule).
8. Repro CI job cadence (per push, nightly or manual): default nightly/manual first, owner decides per push.

## F33 independent native statistics oracle

Specs: [MG-1047](../../../../../specs/1047-mg-1047-stats-oracle-independence-paired-exact/spec.md), [MG-1048](../../../../../specs/1048-mg-1048-stats-oracle-adjustments-bootstrap-parity/spec.md).

### Risks

- Porting by reading stats.py would recreate the translation chain (§3.4): the author works from cited sources only.
- Tight tolerances across runtimes: declared per method; a failure is a finding, never a tolerance change.

### Open questions

- Q1 Separate target from MG-863's mg_oracle_stats: **yes**.
- Q2 `mg_repo_check` using oracle SMF/sha256 sources: **keep as a declared one-way edge for now; F11 decides whether the
  product gets its own reader**.
- Q3 CPython emulation in the native oracle: **not needed for methods**; only if a dataset must match stats.py's draws,
  then verified against published MT19937 vectors.
- Q4 Monte Carlo generator: **PCG32 from the published paper, separately seeded**, not the product xoshiro256** 
  RandomStream.

## F34 independent native theory oracle

Specs: [MG-1049](../../../../../specs/1049-mg-1049-theory-oracle-key-finder-voice/spec.md), [MG-1050](../../../../../specs/1050-mg-1050-theory-oracle-parity-consumers/spec.md).

### Risks

- Porting from Python copies the reference's own mistakes: mitigated by the hand goldens written independently of both.
- Byte-identical JSON depends on number formatting; the oracle writes rationals/integers where possible and a fixed
  documented float format, declared before parity.

### Open questions

- Q1 Port from theory_reference.py or write from the definitions only: **port the reference (plan allows it), tables
  re-transcribed from sources**.
- Q2 "as" profile (unverified): **retire unless a consumer needs it**.
- Q3 Byte-identical vs tolerance for correlations: **byte-identical target; 1e-12 relative declared fallback**.
- Q4 E51/E52 boundary: **separate process with file contract**, no in-process library.

## F39 consent, no-send, budgets and privacy

Specs: [MG-1078](../../../../../specs/1078-mg-1078-authorization-record-real-dry-run/spec.md), [MG-1079](../../../../../specs/1079-mg-1079-share-cap-durable-reserve/spec.md), [MG-1080](../../../../../specs/1080-mg-1080-payload-minimisation-leak-checks-through/spec.md), [MG-1081](../../../../../specs/1081-mg-1081-paid-program-split/spec.md), [MG-1101](../../../../../specs/1101-mg-1101-final-turn-without-tools/spec.md).

### Risks

- Touching live paid code in the window: forbidden; all edits wait for X06; only notes now.
- Contract drift between tool and operator docs: one change, reviewed by research and PM.
- Redaction rewrite reveals text: fail-closed tests and adversarial corpus before switching.

### Open questions

1. New paid program name and location: default `mg_real_run` under tools/real/ (not tests/), built only with the
   research-tools option.
2. Are the 300/600 s and 4096/8192 limits changed in Round 8? Default no change until measured output sizes are
   reviewed; then an owner decision.
3. Does fullsong need a dry path at all? Default yes (preflight parity with production), else refuse the flag.
4. Authorization record location: default owner config outside the repository, path given by argv, never by env.

## F46 reusable native experiment kit and release improvement

Specs: [MG-1042](../../../../../specs/1042-mg-1042-kit-definitions/spec.md), [MG-1043](../../../../../specs/1043-mg-1043-kit-operation-registry/spec.md), [MG-1044](../../../../../specs/1044-mg-1044-kit-attempt-lineage/spec.md), [MG-1045](../../../../../specs/1045-mg-1045-kit-paired-checks-listening/spec.md), [MG-1046](../../../../../specs/1046-mg-1046-kit-dev-corpus-promotion/spec.md).

### Risks

- Rebuilding a runner: guarded by reuse of run.cpp/runall.cpp/journal and a code review rule "no second state
  machine".
- Scope creep into a workflow engine: operations are fixed functions; definitions select, never sequence code.
- Touching live paths during the window: kit code goes in new files; registered-run checks unchanged until X06.
- Promotion becoming a score: record has no numeric overall score field.

### Open questions

1. Definition location before F07 lands: default tests/evidence/kit/definitions for dev only, moved by F07.
2. Lifecycle field on StrategyInfo vs separate table: default separate F19 table (keeps goldens and ABI).
3. Verb names: default `mg_evidence kit validate|plan|run|compare|scaffold`, chosen after the runner inventory.
4. Dev corpus content: default the five MIDI-for-Ableton fixture briefs reduced to synthetic POP-01..06 first;
   research approves.

## G3 advisory hook checks (POP-01)

Specs: [MG-1054](../../../../../specs/1054-mg-1054-finding-type-location-format-actual/spec.md), [MG-1068](../../../../../specs/1068-mg-1068-recipes-interface-validation-cli-mcp/spec.md).

### Risks

- Drifting into a quality score: guarded by the type (no numeric total) and by review of every new code.
- Overlap with existing metrics: facts here are per candidate and located; whole-song metrics stay where they are.

### Open questions

- Q1 Default soft span: **18 semitones, advisory, adjustable per recipe**, as the plan says.
- Q2 Duplicate test ignores velocity: **yes**, and ignores absolute position; a transposed copy is not a duplicate.
- Q3 Where the code lives before F13 exists: **wait for F13's finding type** (no temporary type in the repo).

## Allocation of the ids MG-1000 to MG-1101

The accepted rows are in [round8-plan.md](round8-plan.md). Almost every row there uses the codes below. They stand here word for word
as in the draft; its "§3" is the table of shared files.

### Codes in the rows: start, predecessors, files

- **Start** says when the feature may begin:
  - **PRE**: may start before Sat Dec 12 23:59 EST on round8/* branches. It needs no paid path, measurement host, quiet
    window or RC1 output. Per CLAUDE.md nothing merges into main and no full gate runs before then.
  - **WIN**: starts after Dec 12 23:59 EST. It needs the measurement host, a quiet window or DAW hosts, or it touches
    code the RC1 runs use (mg_evidence defaults, mg_evidence_poll, holdout readers).
  - **X06**: waits for the X06 closeout. This covers the paid path, live runner semantics, retirement of
    freeze/holdout/paper checks, real deletion of specs/, and Python removal.
  - A split value applies per AC.
- **Predecessors** use proposed ids. "chore" means the four-digit id chore verified and merged into round8/integ.
  "(soft)" means implement may start, but the predecessor is needed before pass.
- Cross-slot predecessors use schedule rule 2 (pipelined Spec Kit): specify..tasks may run at once, and implement
  waits until the predecessor reports done.
- **Files** lists what the feature owns. Shared files and their write order are listed in §3 and referenced by key
  (S1..S20).

### Shared files: one writer at a time, in this order (S1 to S21)

| Key | File(s) | Order |
|---|---|---|
| S1 | tools/repo_check/CMakeLists.txt and check registration list; tests/governance/r8/ | MG-1000 creates the folder; later rows append in merge order. Each row owns its own check .cpp |
| S2 | tools/ledger/{validate,commands,premerge,reports,main}.cpp | chore -> MG-1001 -> MG-1003 -> MG-1086 |
| S3 | .github/workflows/*.yml | MG-1011 -> MG-1012 -> MG-1014 (tier jobs) -> MG-1094 (sanitizer jobs, written by F27 on request) |
| S4 | CMakePresets.json (filters, tiers, timing presets) | MG-1008 (timing) -> MG-1014 -> MG-1036 -> MG-1087 |
| S5 | root CMakeLists.txt, cmake/MidiGenesisCompilerFlags.cmake | MG-1012 (repro flags) -> MG-1013 (options) -> MG-1018 (embed function) -> MG-1081 -> MG-1084 |
| S6 | src/CMakeLists.txt targets | MG-1013 (tools/tests options) -> MG-1029/1030 (product split) -> MG-1081 |
| S7 | tests/CMakeLists.txt, tests/cmake/MidiGenesisTestRunners.cmake, tests/** layout | MG-1014 -> MG-1033 -> MG-1034 -> MG-1035 -> MG-1083 -> MG-1084 |
| S8 | entry catalog, tools/evidence/entries, scripts/experiments/eNN, frozen.json/evidence_registry.json rows | MG-1015 -> MG-1016 -> MG-1050 (E51/E52 call sites) -> MG-1082 -> MG-1085 |
| S9 | tools/evidence/** (non-entry) | MG-1023 -> MG-1027 (poll) -> MG-1022 (defaults) -> MG-1019 -> MG-1017 -> MG-1042..1046 (kit, in order) |
| S10 | tools/daw/**, cmake/owner/*_import.cmake | MG-1020 (move) -> MG-1088 -> MG-1090 -> MG-1091 |
| S11 | tests/governance/CMakeLists.txt | MG-1004 -> MG-1021 -> MG-1026 -> MG-1048 -> MG-1050 -> MG-1033 -> MG-1083 -> MG-1087 |
| S12 | src/midi/smf.cpp, src/platform/** I/O, src/core/project.cpp | MG-1025 (I/O) -> MG-1038 (error text, clip helpers) -> MG-1093 (name rule by request) |
| S13 | src/generators/edit.cpp, edit.h | MG-1030 (move) -> MG-1059 -> MG-1060 -> MG-1061. F16 does not edit it |
| S13b | src/generators/song.cpp, song.h, rhythm_arrangement.cpp, include/.../generators/math.h | MG-1063 -> MG-1065 -> MG-1066 -> MG-1067; math.h: MG-1063 -> MG-1061 |
| S14 | src/orchestration/variant_jobs.cpp | MG-1030 (move) -> MG-1059 (nativeVariantGenerator) -> MG-1072 -> MG-1062 |
| S15 | src/ai/privacy.cpp and redaction call sites | MG-1031 -> MG-1080 |
| S16 | src/export/production_midi.cpp | MG-1039 -> MG-1040 -> MG-1091 (:475-518 text) -> MG-1077 (dialog only, no edit here) |
| S17 | src/export/package.cpp | MG-1041 -> MG-1068 (recipe field in the manifest) -> MG-1077 consumes |
| S18 | cmake/OracleIndependence.cmake, tests/oracles/OracleIndependenceTest.cmake | MG-1047 -> MG-1048 -> MG-1049 |
| S19 | src/gui/mainwindow.cpp, src/shell/inspector.cpp/.h | MG-1059 (regenerateSelection only) -> MG-1055 (findings data) -> MG-1074 -> MG-1075 -> MG-1076 -> MG-1077 -> MG-1095 |
| S20 | src/cli/main.cpp option table and dispatch | MG-1030 (move) -> MG-1055 (--findings) -> MG-1068 (recipes) |
| S20b | src/mcp/melody_tools.cpp | MG-1071 -> MG-1072 |
| S21 | src/qt/consent.cpp, src/cli/studio_provider.cpp | MG-896 (if finished as MG-896 after X06, Q3) -> MG-1078 |

### Not allocated here

- R8F01-AC02 (id boundary): done by the chore (governance.r8_mgid_unit, governance.r8_ledger_four_digit).
- R8F38: excluded by the brief.
- F22 group 5 "Safe Open in REAPER": deferred until the owner approves; no id.
- F36 research-owned retirement of the docs/lab tools: research commits, not an MG id.
- MG-896 consent store (unique-branches-review §1): the default is to finish it as MG-896 after X06 with the review
  fixes, before MG-1078 (S21). Re-scoping it into F39 is the owner's choice (Q3).
- F40-fault-map: planning data that folds into the MG-1092 spec. Not a separate id.

### Open questions

1. **tests/r6 and tests/r7 renames**: the F09 note claims them, and so does F24 layout. Default: F24 (MG-1033) owns
   every tests/ move and F09 owns src/ and include/ only, so tests have one writer.
2. **F07-3 prompts** is folded into MG-1018, as the F07 note allows. Default: keep it folded (one id fewer).
3. **MG-896**: finish as MG-896 after X06 (default), or re-scope into F39 (owner).
4. **Row count**: 102 ids, about 2.7 ACs each, in 22 groups. If the PM wants about 50-55 ids, merge the pairs inside
   each group that share files: F01-a/b, F05-a/b, F07-1/2, F08-2/4, F10-a/b, F11-1/2, F11-4/5, F13-c/d, F14-a/b,
   F15-a/b, F16-a/b, F18-b/c, F17-a/b, F19-a/b, F23-3/4, F33-a/b, F34-a/b, F39-B/C, F41-A/B, F43-a/b. Default: keep
   102; smaller ids gate and record more cleanly.
5. **F27-B repro AC**: the master plan has no AC id for the byte-equal release-folder manifest. Default: add it as a
   new R8F27 AC in the next amendment window and name the feature by that AC id. Do not use a pre-assigned MG number.
6. **MG-1010 split start**: AC04 now on dev fixtures, AC05 after the window, AC06 after X06. Default: one id with a
   staged spec, recorded pass only when all three are met. The alternative is three ids.
7. **Wave-3 seams**: MG-1068 (F19-a) has hard predecessors in G7 (CLI layout, bounded JSON). Default: publish
   `recipes.h` as a frozen contract in MG-1068's plan step so G14/G15 can pipeline specify..tasks against it.
8. **Tool-loop final turn (MG-1101)**: the tool loop lives in src/ai/toolloop.cpp, which no other note claims. F39 is
   the nearest owner (paid-call safety: reserve first, never a resend). G18 becomes 6 rows. If the PM wants it with
   G18 at 5, merge MG-1101 into MG-1079 (same reserve code). Default: keep it as its own id.

## Whole planning notes of features that are not built yet

These 11 notes were not shortened: a spec of an open feature names each of them as its source, so the proposed design and the code
facts are still needed. The text is the old text, word for word (commit 873e03360, folder `planning/`); only heading levels and
links are changed. When a feature is built, its note can go the way of the notes above. `F35-python-inventory.tsv` is now
[python-inventory.tsv](../../../../../specs/1084-mg-1084-no-python-policy-retirement/python-inventory.tsv) in the spec folder of MG-1084, and `census/test-census.csv` is in version control at the
same commit.

| Former page | Part | Specs |
|---|---|---|
| `F09-capability-layout.md` | [R8F09 planning note: capability layout and beginner-readable C++](#r8f09-planning-note-capability-layout-and-beginner-readable-c) | [MG-1028](../../../../../specs/1028-mg-1028-dead-code-removal-round-name/spec.md), [MG-1029](../../../../../specs/1029-mg-1029-product-target-split-moves-analysis/spec.md), [MG-1167](../../../../../specs/1167-mg-1167-file-and-function-size-report-no-quota/spec.md), [MG-1168](../../../../../specs/1168-mg-1168-plain-english-comments-on-public-interfaces-from/spec.md) |
| `F20-audition-alternatives-offline.md` | [R8F20 planning note: audition, alternatives and offline inspiration (slot-2)](#r8f20-planning-note-audition-alternatives-and-offline-inspiration-slot-2) | [MG-1096](../../../../../specs/1096-mg-1096-first-offline-song-latency-pop/spec.md) |
| `F22-producer-pack-daw-qualification.md` | [F22 planning note: portable producer song pack and real DAW qualification](#f22-planning-note-portable-producer-song-pack-and-real-daw-qualification) | [MG-1088](../../../../../specs/1088-mg-1088-daw-report-schema-2-exact/spec.md), [MG-1089](../../../../../specs/1089-mg-1089-pack-clip-placement-check/spec.md), [MG-1090](../../../../../specs/1090-mg-1090-scripted-daw-edit-reimport-compare/spec.md), [MG-1091](../../../../../specs/1091-mg-1091-daw-qualification-support-claims/spec.md) |
| `F23-progressive-controls-accessibility.md` | [F23 planning note: progressive controls, accessibility and producer tasks](#f23-planning-note-progressive-controls-accessibility-and-producer-tasks) | [MG-1095](../../../../../specs/1095-mg-1095-more-space-control-owner-sessions/spec.md) |
| `F31-hybrid-experiment-disposition.md` | [R8F31 planning note: hybrid experiment disposition and selective native behavior migration](#r8f31-planning-note-hybrid-experiment-disposition-and-selective-native-behavior-migration) | [MG-1015](../../../../../specs/1015-mg-1015-42-entry-crosswalk/spec.md), [MG-1085](../../../../../specs/1085-mg-1085-entry-retirements-kit-migration/spec.md) |
| `F35-native-python-closure.md` | [R8F35 planning note: native Python closure and retirement](#r8f35-planning-note-native-python-closure-and-retirement) | [MG-1084](../../../../../specs/1084-mg-1084-no-python-policy-retirement/spec.md) |
| `F36-offline-citation-source-checks.md` | [R8F36 planning note: minimal native offline citation and source checks](#r8f36-planning-note-minimal-native-offline-citation-and-source-checks) | [MG-1017](../../../../../specs/1017-mg-1017-native-offline-mg-evidence-sources/spec.md) |
| `F40-reliability-recovery-security.md` | [R8F40 planning note: reliability, recovery, security and portability (slot-2)](#r8f40-planning-note-reliability-recovery-security-and-portability-slot-2) | [MG-1094](../../../../../specs/1094-mg-1094-sanitizers-platform-matrix-review/spec.md) |
| `F40-fault-map.md` | [R8F40-A fault map (temporary planning data, folds into the F40 spec)](#r8f40-a-fault-map-temporary-planning-data-folds-into-the-f40-spec) | [MG-1094](../../../../../specs/1094-mg-1094-sanitizers-platform-matrix-review/spec.md) |
| `F41-qualification-integration-readiness.md` | [R8F41 planning note: product qualification, stabilization and integration readiness (slot-2)](#r8f41-planning-note-product-qualification-stabilization-and-integration-readiness-slot-2) | [MG-1051](../../../../../specs/1051-mg-1051-typed-release-checklist-exact-candidate/spec.md), [MG-1097](../../../../../specs/1097-mg-1097-preliminary-qualification/spec.md), [MG-1098](../../../../../specs/1098-mg-1098-final-readiness/spec.md) |
| `F43-final-documentation.md` | [R8F43 Final documentation content and count/link acceptance: planning note (static, no ids yet)](#r8f43-final-documentation-content-and-countlink-acceptance-planning-note-static-no-ids-yet) | [MG-1100](../../../../../specs/1100-mg-1100-14-final-documents/spec.md) |

### R8F09 planning note: capability layout and beginner-readable C++

Status: static planning only (no MG ids, no bind). Branch `round8/plan-g2-f02` at e2e2415c6 (cut from
`round8/integ`). Numbers are from `git ls-files`/`git grep` at that revision; F05's census replaces them when it lands.

#### 1. Scope from the plan

Plan handle R8F09 (master plan §6), phase 2A, entry F05 and F08. Owner/reviewer: architecture and subsystem owners.
Organize active source and tests by subsystem, remove round names, split by cohesion/coupling/churn/build impact,
delete dead code only after a static, dynamic and external caller audit. Small clear functions, comments that explain
musical intent. Mechanical parity, stable public ids, explicit migrations. Exit: independent beginner walkthrough,
before/after outputs, include/link graph, measured build change, compatibility tests, no line quota.

Acceptance cases: R8F09-AC01 mechanical move (MGL compile, project save/export, public command behavior unchanged),
AC02 dead-code proof (dynamic registration and external API searched; unresolved caller blocks), AC03 file cohesion
(split a large unit; review call flow, include graph, build timing; no cycles), AC04 round names (rename by capability,
historical ledger stays readable, old evidence paths in Git unchanged), AC05 beginner walkthrough (a reviewer who is
not the author traces a scoped generation error), AC06 external compatibility (.mgproj/MGL/CLI/MCP ids unchanged or
explicitly migrated). Old ids: 4A, 8B, 13B (§9), B01, B09..B13, L05, L06.

#### 2. Current facts

- Product code: `src/` has 24 subsystem folders and `include/midigenesis/` 502 headers (44,665 lines). Largest
  folders: gui 279 files/49,455 lines, orchestration 105/39,795, analysis 78/29,445, cli 67/21,560 (59 flat
  `studio_*` files), generators 46/15,585, mgl 37/16,067, workspace 58/15,740, mcp 38/13,767.
- Tooling: `tools/repo_check` 132 files/63,411 lines, `tools/evidence` 153/49,448, `tools/ledger` 46/10,998.
  Tests: 1,318 C++ files/325,788 lines.
- One core library. `src/CMakeLists.txt:6-11` globs 16 modules (core, midi, theory, generators, ai, analysis,
  evolution, export, mgl, orchestration, workspace, pianoroll, timeline, arrange, shell, composer) into one static
  `mg_core` (`:46`). The module comment at `src/CMakeLists.txt:1-5` is stale (it omits `ai`). There are no per-
  subsystem targets, so there is no enforced dependency direction between, say, generators and orchestration.
  The Qt-free rule is enforced by a configure-time link check and `governance.qt_free_core` (CLAUDE.md).
- Round names in active paths: none in `src/` or `include/` file names. 14 in `tools/repo_check/checks/`
  (`r6_274_text.h` .. `r6_284_util.h`, `round3_*.cpp` .. `round6_migration.cpp`). Tests: 3,250 files under `tests/r6`,
  96 under `tests/r7`, 22 `tests/*.cmake` files named `round3_*`..`round5_*`/`r6_*`, targets `mg_r6_testkit`
  (`tests/r6/corpus/testkit.cmake:6`) and `r7_entry_cases` (`tests/r6/r7/entry_cases.cmake:5`), 196 CTest names
  `governance.r6_*`/`r7_*`. 46 symbol-level `r6`/`r7` hits in src/include.
- Comments: 17,879 comment lines in src/include; 6,473 lines carry an `MG-NNN` id; about 702 comment lines point at
  docs/ or specs/ paths. Many comments record history (which MG added what) rather than musical intent.
- Hotspot translation units (lines): `src/theory/fixtures_v1.cpp` 3,795; `tools/repo_check/checks/round6_migration.cpp`
  2,361; `src/workspace_qt/sqlite_store.cpp` 2,234; `src/gui/studio_shell.cpp` 2,138; `src/gui/mainwindow.cpp` 2,087;
  `tools/ledger/round.cpp` 1,758; `src/cli_ws/ws_cli.cpp` 1,713; `src/workspace/service.cpp` 1,436;
  `src/gui/panels.cpp` 1,378; `src/mgl/parser.cpp` 1,338.
- Bytes that must not change: workspace schema SQL files are sha256-pinned (`src/workspace/schema.cpp:39-47`) and
  their first comment lines name spec paths. Do not edit them, not even comments.
- Runtime docs reads exist in product headers (`include/midigenesis/theory/fixtures.h:46-50`,
  `include/midigenesis/analysis/metric_cards.h:20`, `analysis/corpus.h:26-27`, `src/analysis/corpus_attributes.cpp:18-20`,
  `src/analysis/corpus_holdout.cpp:20`). Those belong to F07 (canonical resources), not F09.

#### 3. Proposed design

Work in mechanical, behavior-neutral steps, one subsystem per feature, each with its own parity proof.

1. Target graph first (B01, B13). Split `mg_core` into a few static libraries along the real include graph from F05,
   for example `mg_music` (core, midi, theory, timeline), `mg_generate` (generators, evolution, arrange, composer),
   `mg_analyze` (analysis), `mg_lang` (mgl), `mg_export`, `mg_ai` (ai, orchestration), `mg_workspace` (workspace,
   shell, pianoroll), with `mg_core` kept as an INTERFACE target that links them all, so callers do not change.
   Enforce the direction with `target_link_libraries` only (no new checker). Cycles found by F05 decide the exact cut;
   a cycle is broken by moving a header, not by adding an abstraction.
2. Round names (AC04, 8B). Rename `tools/repo_check/checks/r6_*`/`roundN_*` by capability, rename the two round-named
   test targets and the `tests/r6`, `tests/r7` folders by subsystem (for example `tests/evidence/entries/`,
   `tests/research/`). CTest names: keep old names as the stable public ids where gates, CI, the census or ledger
   evidence cite them; rename only names no record cites, with a name map in the feature evidence. Never change old
   evidence paths in Git.
3. Cohesion splits (AC03, B10). Only where F05/F06 show build or churn cost: start with `src/gui/studio_shell.cpp`,
   `src/gui/mainwindow.cpp`, `src/workspace/service.cpp`, `src/mgl/parser.cpp`. Generated or table-like files
   (`theory/fixtures_v1.cpp`) stay whole unless F07 moves the data out. Each split records the include graph and a
   same-host build time before and after (when the measurement host is released).
4. Dead code (AC02, 13B, L06). Candidate list from F05 (unreferenced symbols) plus dynamic registration (tool
   registry, MCP tools, CLI verbs, strategy registries) plus external surface (.mgproj, MGL, CLI, MCP). A candidate is
   deleted only with a caller map showing no required caller; anything unresolved stays.
5. Readability (AC05, L05). Rewrite history comments into short intent comments where a file is touched anyway; move
   MG-id history to the ledger, which already has it. Do not chase a comment or line quota. The walkthrough is the
   acceptance: a reviewer who did not write the code traces a scoped regeneration error through validation, lock check,
   candidate and commit, and writes the notes into the feature evidence.

#### 4. File ownership

F09 owns, one subsystem at a time: `src/CMakeLists.txt` target definitions, file moves inside `src/<subsystem>` and
`include/midigenesis/<subsystem>`, `tests/r6` and `tests/r7` folder renames, `tools/repo_check/checks/r6_*` and
`round*` renames. Each F09 feature declares its subsystem; two F09 features never share a subsystem.
Not F09: docs-reading code (F07), shared JSON/path/hash/process helpers (F08), regex and redaction code (F10),
`tools/ledger/*` (F02 and the id chore), workspace schema SQL (frozen bytes), anything F14/F15 edit in
`src/generators/edit.cpp` (sequence after them or before them, never in parallel).

#### 5. Predecessors

F05 census (include/link graph, fan-in, churn, dead-symbol list, dynamic reads), F08 shared utilities (so moves do not
copy duplicates), F06 timing baseline for measured build change. F27's CMake option/target split should land first or
be designed together: both edit `src/CMakeLists.txt` and the root `CMakeLists.txt`. Recommend F27 owns the
tools/tests option split and F09 owns the product target split.

#### 6. Independent oracle and tests

- AC01/AC06: before/after goldens produced by the old binary on dev fixtures: MGL compile canonical plan and note
  events, project save bytes, SMF export bytes, CLI `--help`/exit codes, MCP tool list JSON. Compared with
  `cmake -E compare_files`; produced once before the move by a reviewer, not by the mover.
- Graph: configure must fail on a planted forbidden link (for example `mg_music` linking `mg_ai`).
- AC02: a planted unused wrapper that is reached only through dynamic registration must be kept by the audit.
- AC04: a name inventory diff (`git grep` of old names) must be empty in active paths and unchanged in ledger,
  evidence and docs history.
- Targeted tests per subsystem (cycle-time rule 2), plus the full gate only at integration.

#### 7. Risks

- Renaming CTest names breaks the census rows (OD-R8-15), gate known-flaky lists and ledger check evidence. Keep names
  until F24 owns a mapped rename.
- Splitting `mg_core` changes link order and static-initialization of self-registering tables. Test that every
  registry count is unchanged after the split.
- Large folder moves conflict with every other branch. Do them in a quiet window, one subsystem per merge, right after
  a `round8/integ` update.
- Beginner readability is judged by people; record the reviewer and notes, no score.

#### 8. Open questions (recommended defaults)

1. How many core libraries? Default: as few as the measured include graph supports cleanly (about 5-7); `mg_core`
   stays as the umbrella name for compatibility.
2. Keep old CTest names? Default: yes until F24 maps them; new names only for new tests.
3. Comment cleanup scope? Default: only in files a feature already touches; no repository-wide comment pass.
4. `tests/r6` rename timing? Default: after F24's test map, because 3,250 files move and every test path in evidence
   changes.

### R8F20 planning note: audition, alternatives and offline inspiration (slot-2)

Static planning only. No MG ids, no bind, no Spec Kit, no builds or test runs. Branch `round8/plan-g1-census`, input
revision `e2e2415c6`. Test names below come from the F05 census (`census/test-census.csv`).

#### 1. Scope

Plan handle R8F20 (§6), the reuse matrix row "variant_jobs, compare_dock, candidate_decisions_panel, ab_audition,
FluidSynth" (§3.2), POP-01..03 and POP-06 (§3.3), creative metrics (§4.2). Phase 2B/2C. Entry: F14 seam, F19 early
recipe, F17 for the full song. Rule: audit and extend; no new alternative engine, no second preview engine.

Acceptance references:
- **R8F20-AC01** First offline song (human task where applicable): clean install, no key, no network; compose and
  audition a short sketch; transport spy detects any call.
- **R8F20-AC02** Diversity: several seeds/variants of one brief; canonical events compared; duplicates collapsed or
  marked; metadata-only differences not counted.
- **R8F20-AC03** Aligned audition (human task where applicable): two variants at the same selected bar; switch and
  stop; common origin, no stuck note; cancel clears preview.
- **R8F20-AC04** Reject all: shared with R8F14-AC04; own assertion: accepted song exact; crash during preview recovers.
- **R8F20-AC05** AI refusal: unavailable provider or denied consent; explicit offline choice; reason shown, no silent
  retry; mock proves zero transport.
- **R8F20-AC06** Latency: same host, generation/render/preview timed apart; no duplicate/corrupt result for speed.

Exit (§6): offline no outbound, actual distinct playable alternatives, duplicate handling, no accepted-state mutation
before accept, playback/cancel/recovery, first-song target measured, actual feedback or "not evaluated".

#### 2. Current facts (file:line at e2e2415c6)

- **Variant jobs.** `src/orchestration/variant_jobs.cpp` (609 lines): `VariantJobService::request` :389, `next` :483,
  `finish` :538, `run` :593, `cancelRemaining` :475, `writeNotRun` :459. `nativeVariantGenerator` :330-356 copies the
  base score, calls `edit::regenerateRegion` with only the seed changed, and stores a `patchBetween` note patch
  (requests 0, tokens 0). **No duplicate or distinctness check** exists in variant_jobs.cpp or candidate_store.cpp
  (no match for duplicate/identical). Two seeds that give the same notes become two candidates. This is the AC02 gap.
- **Candidates and decisions.** `src/orchestration/candidate_store.cpp` (339 lines);
  `src/gui/candidate_decisions_panel.cpp`: accept "exactly the previewed part" (:118-120), reject keeps the music and
  can be withdrawn (:121-126, MG-509 disposition :198), selection change invalidates the preview (:170). Accept-only-
  what-was-previewed already exists; AC04 must prove it at the service layer, not only the widget.
- **A/B audition.** `src/export/ab_audition.cpp` (80 lines): `prepareAbPair` :25 aligns channel/program/mute/solo/
  volume/pan to A and lists each alignment (:39-49); `planAbSwitch` :69 keeps the position and reports bar/beat (:75).
  Controller and panel: `src/gui/ab_audition_controller.cpp` (205), `src/gui/ab_audition_panel.cpp`. Compare dock:
  `src/gui/compare_dock.cpp` (160). Transport: `src/core/transport.cpp`, `include/midigenesis/qt/transport.h`,
  `include/midigenesis/qt/transport_counters.h` (the counter a no-send spy can read).
- **Start and quick start.** `src/composer/quickstart.cpp` (330): draft text/parse (:95, :106) carries a provider
  reference (:100, :131); folder name and location checks (:137, :153). `src/gui/start_screen.cpp` (342).
  Owner amendment 2026-12-01 (CLAUDE.md): AI is offered first; offline fallback always announced.
- **Existing tests (keep, map):** core.variant_jobs, core.variant_ranking, core.ab_audition, core.candidate_store,
  core.candidate_rejection_standalone, core.candidate_branch_promotion_standalone, core.compare_sync,
  core.timeline_compare, core.transport_standalone, core.offline_fallback, core.shell_first_run,
  core.shell_start_screen, release.offline_pre_acceptance, release.offline_smoke, ux.studio2_first_song,
  test_variant_generation_panel, test_candidate_decisions_panel, test_ab_audition, test_loop_region_audition,
  test_offline_fallback_panel, test_quick_start_wizard, test_start_screen, test_transport_service,
  test_transport_state, test_crash_after_candidate, test_composer_journey, test_qnam_no_resend.

#### 3. Proposed design

Smallest changes on top of what exists:

1. **Distinctness (AC02).** A Qt-free function in orchestration: canonical note events of the changed region (track,
   pitch, start tick, end tick, velocity, channel; sorted multiset) hashed per candidate. `finish` records the hash;
   a candidate equal to an earlier one in the same job is stored as `duplicate_of <id>` (kept, not counted toward the
   requested number, shown as "same notes as take N"). Metadata (name, seed, provider) never enters the hash. Default:
   mark, do not drop (all attempts stay visible). Optional bounded retry with the next seed, counted and shown, never
   hidden; default off.
2. **Factual difference.** Reuse `patchBetween` and compare_dock: show per take "N notes changed in bars a-b, tracks
   x". No similarity score.
3. **Aligned audition (AC03).** Extend `planAbSwitch` to start both sides from the same selected bar (common origin in
   ticks) and send all-notes-off on switch and stop. Test with a fake output that records note on/off pairs; any
   unmatched note-on after stop fails.
4. **Reject all / no mutation before accept (AC04).** Service-level check: after N takes and reject-all, the head
   revision hash equals the pre-job hash. Crash during preview: reuse test_crash_after_candidate pattern; restart
   recovers the job as `not_run`/kept candidates, head unchanged.
5. **AI refusal (AC05).** No new UI: verify start-screen and variant paths with provider unavailable and consent
   denied: visible reason, explicit "continue offline" choice, transport counter stays zero, no second provider tried.
   Shared with F39's no-send boundary (F39 owns consent code; F20 only adds the journey assertions).
6. **First offline song and latency (AC01, AC06).** Pop recipe from F19 on a clean profile with networking blocked
   (existing offline probe, release.offline_pre_acceptance pattern). Time generation, render and preview apart,
   using the F06 sample manifest; only in released quiet windows. The 60 s first-sketch figure is a target to measure,
   not a claim. Human task (owner) recorded or "not evaluated".

#### 4. File ownership

F20 owns: `src/orchestration/variant_jobs.cpp` except `nativeVariantGenerator` (F14 owns it, per the F14 note on
`round8/plan-g3-f19` §4), `include/midigenesis/orchestration/variant_jobs.h`, `src/orchestration/candidate_store.cpp`,
`src/export/ab_audition.cpp` + header, `src/gui/{ab_audition_controller,ab_audition_panel,compare_dock,
candidate_decisions_panel,variant_generation_panel}.*`, new `tests/core_standalone/variant_distinct_check.cpp`,
`tests/core_standalone/audition_align_check.cpp`, and journey assertions added to existing tests listed above.
Reads only: `src/generators/edit.cpp` (F14), F19 `recipes.h`, consent/transport counters (F39), `src/composer/
quickstart.cpp` and `src/gui/start_screen.cpp` (read; a change there goes through F23, which owns UI flow).
Not touched: generators, export pack (F11/F22), privacy/consent (F10/F39), CMake/presets (F27).

#### 5. Predecessors

F14 (scoped regeneration safety, the variant generator seam), F19 initial recipe interface (pop), F06 baseline
(current variant outputs for parity), F39 no-send boundary for AC05, F17 only for full-song alternatives. F46 kit for
repeatable diversity runs on the dev panel.

#### 6. Independent oracle and tests

- AC02: hand-built compositions where two seeds give identical notes, notes equal but metadata different, and one
  pitch different; expected duplicate flags written by a reviewer. Event extraction through the independent SMF reader
  (`tests/oracles/fileformat/smf.cpp`) on exported takes, not through mg_core's own patch.
- AC03: recording fake MIDI output; expected on/off pairing computed by hand.
- AC04: head revision hash before/after; crash via the existing crash-test process pattern.
- AC05: transport counter and offline probe; planted call must fail the test.
- AC01/AC06: human task log and timing samples, or "not evaluated" / "not measured".

#### 7. Risks

- Most diversity comes from seeds through one generator: many takes may be near duplicates. Mark them honestly;
  real diversity work belongs to F18/F19 recipes, not to F20.
- UI changes collide with F23 (accessibility, progressive controls): keep F20 to service logic and existing panels.
- Timing claims without a quiet window: report "not measured".

#### 8. Open questions (recommended default)

1. Duplicates: mark or drop? Default: mark and keep, not counted toward the requested number.
2. Auto-retry on duplicate? Default: off; a visible "try another seed" action instead.
3. Near-duplicates (one note differs)? Default: report the factual difference only; no threshold.

#### 9. Proposed grouping

- **F20-A (Qt-free):** distinctness hash and duplicate marking, reject-all/no-mutation service check, aligned switch
  plan (AC02, AC04, AC03 core logic).
- **F20-B (studio):** panels show duplicates and factual difference, stop/cancel all-notes-off in the controller,
  AI refusal journey assertions (AC03 UI, AC05).
- **F20-C (qualification):** first offline song and latency on the pop slice, human task or "not evaluated" (AC01,
  AC06); runs with F41 preliminary qualification.

### F22 planning note: portable producer song pack and real DAW qualification

Static planning only (no MG ids yet, no Spec Kit, no build, no DAW run). Branch `round8/plan-f07-f08`, cut from
round8/integ e2e2415c6. Line numbers are at that commit.

#### 1. Scope

Plan handle R8F22 (master plan §6), phase 2C (pop first), then 6A (host qualification). Entry F11, F20, existing
export and the REAPER audit (§3.2, §3.5). Reuse production_midi/export_assistant, the owner REAPER CMake launcher, the
ReaScript and the native comparator; the Lua moves through F07. Qualify SMF export version 3 and section clips with an
exact note report and a real host edit/export/reimport. Archived report replay is not fresh host evidence. Ableton
stays a manual operator task until automation is qualified. Custom drag deferred (OD-R8-12); optional safe
"Open in REAPER" only after preliminary qualification and explicit owner approval.

Acceptance references (§6.2), all manual/host where applicable:
- **R8F22-AC01** whole song: named SMF 1 with tempo changes; import, play, export/reimport; required events within the
  stated host policy; an unverified host is "not run".
- **R8F22-AC02** aligned tracks (shared with R8F12-AC01): alignment correct, workaround explicit; shifted track
  detected.
- **R8F22-AC03** tempo/meter: odd meter and tempo change; actual map behavior recorded with host version.
- **R8F22-AC04** edit: one intentional host note edit; export and compare; only the expected edit/normalization;
  unexplained loss blocks support.
- **R8F22-AC05** file handoff: standard export/open folder; optional approved Open in REAPER preserves the active
  project; no pass claimed for deferred drag.
- **R8F22-AC06** support claims: guide claims only tested support; unverified wording rejected.

Exit: whole song, aligned stems/clips with verified host placement, exact note/map/declared expression comparison
with documented normalization; real REAPER and available declared host evidence; no unsupported claim or silent loss;
standard export fallback.

#### 2. Current code facts

- Launcher: cmake/owner/reaper_import.cmake (111 lines). Starts the given REAPER once with
  `-nosplash -new <lua>` (:7, :47, :58), jobs in environment, timeout capped at 300 s (:23-26), done marker, exit 4
  "SKIPPED" without REAPER (:16), log with the profile path redacted. The import dialog answer ("expand tracks, tempo
  map, markers") is a one-time owner choice (:12-14).
- ReaScript: docs/lab/engineering/owner-tools/daw/reaper_import_check.lua (258 lines). Imports with
  `InsertMedia(file, 1)` into an empty project (:198, :202), deletes all tracks between jobs (:69), opens a blank
  project with `noprompt:` and runs action 40004 Quit (:249-258; `MG_REAPER_NO_QUIT` skips it). Optional render uses
  "the most recent render settings" (action 42230, :221): it depends on global host state.
- The script already iterates every note with `MIDI_GetNote` (:85) but reports only counts, pitch range,
  first/last QN and seconds, channels (:99-106), and per-CC/program lists (:107-115). No per-note tuple list; no
  edit step; no host export.
- Comparator: `mg_repo_check daw-reaper-reports` / `daw-ableton-reports` (tools/repo_check/checks/daw_reports.cpp:1-25),
  using the independent SMF oracle (:30-31). CTest `governance.daw_reaper_reports` reads
  `.autonomy/evidence/MG-104` (tests/repo_check/batches/r6-280.cmake:24-26), which is gitignored (.gitignore:82-85)
  and not backed up: on a fresh clone the check has no data.
- Guide: docs/lab/reference/guides/daw-compatibility.md: REAPER 7.86/x64 portable, 41 files twice on 2026-12-01 with
  SMF export version 2 (:16-22); version 3 is current and not qualified (:36-37); Ableton Live 12.4.16 attempt not
  completed (:13); FL Studio, Cubase pending; Logic macOS only.
- Ableton: cmake/owner/ableton_import.cmake (298 lines) stages the MIDI Remote Script
  docs/lab/engineering/owner-tools/daw/ableton/MidiGenesisCheck (:12, :180); Live runs it only after the user selects it
  as a Control Surface (:10). Live's Object Model cannot read programs, controllers or the tempo map
  (daw_reports.cpp:20-22).
- Product pack and checklist: src/export/production_midi.cpp:475-518 writes `daw_import_checklist.md` with
  "pending human validation"; stems.json `smf_export_version` (:559).

#### 3. Proposed design

##### 3.1 Extend the ReaScript report (no new reporter)

- Per take: sorted tuple list `(channel, pitch, velocity, start_ppq, end_ppq, start_qn, end_qn, muted)`, repeated
  identical events kept; per-event CC/program/bend with time; markers with start/end; tempo/meter list; item
  position and length (clip placement).
- Report `schema_version` 2; old reports stay version 1 and keep their comparison.
- Edit mode (scratch only): one deterministic note edit with `MIDI_SetNote` + `MIDI_Sort` on a named job, report
  pre/post. Host export with REAPER's own Export Project MIDI only if the installed version can do it without a
  dialog; otherwise the owner does that step (checklist line) and the script reimports.
- Render: either pass explicit render settings or drop the render step from qualification (open question 2).

##### 3.2 Extend the native comparator (daw_reports.cpp)

- Compare every note tuple to the oracle's spans in rational QN with a tolerance derived from division and report
  precision (6 decimals today); the result lists the exact differing notes.
- Pack mode: import all stems at one origin; check role names, common start, leading silence, tail length; clips at
  their declared absolute start versus the manifest interval; one tempo map (no duplicate conductor).
- Edit mode: expected delta computed by the comparator from the job spec (one changed note), not from the host.
- Version gate: the newest run must match the current `kSmfExportVersion` (3) before the guide may claim support.

##### 3.3 Evidence and claims

- Each qualification run keeps inputs, reports, host version and hashes; the comparison summary (small JSON) is
  committed under a tracked path so the governance check has data on a clean clone (open question 3).
- Guide rows are generated from the latest comparison summaries: passed, failed or not run. Wording outside that
  table is reviewed against it (AC06).
- Ableton: a manual operator checklist (import, edit one note, export, reimport) with files and observed notes;
  automation only after the control-surface path works.

##### 3.4 Optional Open in REAPER

Deferred until the owner approves after preliminary qualification. If approved: a separate script mode that opens a
new project tab, imports, never runs the clear/quit steps, never saves, and falls back to "open folder".

#### 4. File ownership and shared-file write order

F22 touches: `tools/daw/reaper_import_check.lua` and `tools/daw/ableton/**` (after F07's git mv; F22 edits content
only), `cmake/owner/reaper_import.cmake`, `cmake/owner/ableton_import.cmake` (after F07's path update),
`tools/repo_check/checks/daw_reports.cpp`, `tests/repo_check/batches/r6-280.cmake` (data path only),
`src/export/production_midi.cpp:475-518` (checklist text only), the DAW guide table, and new fixtures
`tests/daw/` (job lists, tiny MIDI inputs).

Shared-file order: F07 (move scripts) -> F11 (pack, clips, stems.json v3 in production_midi.cpp and package.cpp)
-> F22 (checklist text, report/comparator) -> F23 (UI). F22 does not edit `src/export/package.cpp` or
`src/gui/mainwindow.cpp`; any UI for Open in REAPER goes to F23 after owner approval.

#### 5. Predecessors

F07 (script location), F11 (pack contract, clip manifest, oracle reporting mode and QN helper), F20 (audition, for
the pop task), F06 (baseline). Host runs need the measurement host released (no runs in the paid window).

#### 6. Independent oracle and test plan

- Native, no host: planted report fixtures (hand-edited JSON) against tiny MIDI inputs: one changed interior pitch,
  duration and velocity with the same count/range must fail; a shifted stem must fail; a duplicated tempo map must
  fail; an unchanged report must pass. Runs in CTest without REAPER.
- Host (owner/operator, recorded): REAPER current version: whole-song SMF 1 with tempo changes (AC01), four aligned
  stems with silent bars (AC02), 7/8 to 4/4 (AC03), one scripted note edit plus host export and reimport (AC04),
  standard export folder handoff (AC05). Missing REAPER = "not run", never pass.
- Ableton: manual checklist with files; Live's unreadable fields listed as unreadable.
- Guide review against the comparison table (AC06).

#### 7. Risks

- Scratch project deletion and quit must never touch a user session: keep `-new` instance, refuse if a project path is
  supplied, keep `noprompt:` only on the scratch project.
- Render step depends on the owner's global render settings.
- Evidence is local only; a lost `.autonomy/evidence` folder loses host proof (owner backup rule applies).
- Host rounding: REAPER positions in QN at 6 decimals; derive tolerance, do not widen it after a failure.
- Licensing: REAPER evaluation licence; no purchase or install by the agent.

#### 8. Proposed MG groupings

1. **Exact note report and comparator**: report schema 2 per-note tuples and per-event controls; comparator
   exact compare with planted negatives (AC01, AC03 native part).
2. **Pack and clip placement check**: stems at one origin, clip intervals, single conductor (AC02 native part).
3. **Scripted edit and host roundtrip**: MIDI_SetNote edit, host export (or owner step), reimport and delta compare
   (AC04).
4. **Qualification evidence and support claims**: tracked comparison summaries, generated guide table, Ableton manual
   checklist, version gate on export version 3 (AC06, AC05 standard handoff).
5. (Deferred, owner approval) **Safe Open in REAPER** mode.

#### 9. Open questions (recommended default)

1. Host export step: automate through a REAPER action or keep it manual? Default: manual owner step unless the
   installed version exports without a dialog; record the version either way.
2. Render step in qualification: keep with explicit settings or drop? Default: drop; audio preview is F20's scope.
3. Where qualification summaries live so CTest works on a clean clone? Default: small comparison JSON under
   `tests/daw/evidence/` (tracked), raw reports stay local.
4. Ableton automation: retry the control-surface path or stay manual? Default: manual checklist for Round 8.
5. Which hosts are "declared": REAPER only, or REAPER plus Ableton? Default: REAPER qualified; Ableton listed as
   manual result or "not run".

### F23 planning note: progressive controls, accessibility and producer tasks

Static planning only (no MG ids yet, no Spec Kit, no build, no GUI run). Branch `round8/plan-f07-f08`, cut from
round8/integ e2e2415c6. Line numbers are at that commit.

#### 1. Scope

Plan handle R8F23 (master plan §6), phase 2C/6A. Entry F20, F13, F22 (early). Owner/reviewer: Studio UX and
independent QA. Audit existing workspaces and shortcuts, remove redundant steps, keep professional controls. Task
paths: first song, import+lock, arrange, repair, export. Keyboard focus, accessible names, layout, cancel, recovery.
Plain-language controls only when their note effect is understandable. Real owner/volunteers only; no paid or
simulated participants.

Acceptance references (§6.2):
- **R8F23-AC01** first task: no account/project; offline compose, audition, export; real time/completion/friction;
  no simulated participant (also the shared execution of R8F12-AC06).
- **R8F23-AC02** develop idea: owned synthetic hook; import, lock, accompany, accept, undo; hook exact, scope clear;
  stale revision handled.
- **R8F23-AC03** keyboard: core tasks keyboard only; focus and accessible names; focus loss tested.
- **R8F23-AC04** layout: small window, platform fonts, switch modes/panels; no critical control unreachable;
  assistive tech marked unverified when absent.
- **R8F23-AC05** recovery: invalid brief or export failure; cause and action clear, project intact; no hidden resend.
- **R8F23-AC06** plain controls: an approved "more space" control; compare actual selected notes; effect understandable,
  locks unchanged; ambiguity disclosed.

Exit: real task completion/time/friction/kept music; automated and assistive-tech/manual results kept apart; no
invented participants or success quota; a usable fallback stays.

#### 2. Current code facts

- Shell model: five workspaces Compose, Edit, Arrange, Analyze, History and two levels Simple/Professional
  (include/midigenesis/shell/presentation.h:27-37). Level switch view-only, Ctrl+Shift+L, Professional docks hidden
  at Simple and restored later (src/gui/level_presenter.h:1-12; level_presenter.cpp 103 lines). Critical controls per
  workspace: `criticalControls` (include/midigenesis/shell/responsive.h:95).
- Large UI files: src/gui/mainwindow.cpp 2,087 lines (classic window), src/gui/studio_shell.cpp 2,138 (Studio 2.0
  shell), src/shell/inspector.cpp 325 (context inspector, MG-398), src/gui/quick_start_wizard.cpp 348,
  src/gui/export_assistant_dialog.cpp 214. src/gui has 280 files.
- Accessibility: 782 `setAccessibleName` calls in src (most in src/gui/panels.cpp 75, plan_editor_panel.cpp 31,
  generator_browser.cpp 22); 167 `QKeySequence`/`setShortcut` sites, 70 in mainwindow.cpp.
- Export entry points: mainwindow.cpp:328-332 (export assistant, MG-524), :710 (bundle folder dialog), :714-715
  ("Export production MIDI...", MG-295).
- Regenerate selection: mainwindow.cpp:1668-1684 (owned by F14, see below).
- No "more space" or similar plain-language control exists today (grep for "more space"/"moreSpace" finds nothing).
- Existing automated tests (tests/gui, 181 files, offscreen): test_accessibility_gate (keyboard traps, Space on buttons,
  naming scan in both shells, MG-541), test_round4_accessibility_gate, test_accessible_naming, test_focus_traversal,
  test_keyboard_journey (KJ-01..KJ-21 key-only journey, MG-568; its catalogue lives in a docs file,
  docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md, which F07 should note), test_keyboard_action_map,
  test_shortcut_help, test_responsive_layout (1280x720 at scale 1, 1.5, 2; MG-402), test_first_run_accessibility,
  test_quick_start_wizard (cancel creates nothing, occupied folder refused, MG-448), test_studio_recovery (MG-346),
  test_export_assistant, test_composer_journey. Core-side: tests/core_standalone/pianoroll_keyboard_check.cpp,
  pianoroll_focus_check.cpp, accessible_arrangement_check.cpp, composer_access_check.cpp.
- So F23 is mostly audit, task paths and gaps, not new accessibility infrastructure.

#### 3. Proposed design

##### 3.1 Audit first (no code)

One table per task path (first song, import+lock+accompany, arrange, repair, export): steps, clicks/keys, dialogs,
existing test that covers it, gaps. Done from the code and an offscreen run of the existing journeys, not from guesses.
Remove a step only when the table shows it is redundant; keep Professional controls reachable.

##### 3.2 Task-path fixes (small, reuse existing widgets)

- First task (AC01): quick-start wizard offline default already exists; make audition and export reachable from the
  result without leaving Compose (one action each, reuse export assistant and audition).
- Develop idea (AC02): import hook, lock, accompany, accept/undo use the workspace service and F14 regeneration; F23
  adds only the visible scope (which bars/tracks change) and the stale-revision message.
- Recovery (AC05): invalid brief and export failure show cause and next action in one place (status/alert), project
  untouched; no provider call on retry unless the user asks (offline default; no resend).
- Plain control (AC06): only after the owner approves the control; it maps to an existing generator option with a
  shown before/after note diff of the selection; locks unchanged. Ambiguity shown in the tooltip/report.

##### 3.3 Accessibility checks extended, not replaced

- Extend the naming scan and focus traversal to new and changed controls; add a keyboard-only test for each task path
  (reuse the KJ journey harness).
- Layout: add a small-window case (for example 1024x640) to test_responsive_layout and a large platform font case;
  record assistive-tech results (Narrator/NVDA) only when a person ran them, else "not run".

##### 3.4 Human task sessions (6A)

Owner (and volunteers if any) run the task paths with real files; record time, help needed, kept material,
frustration and next improvement; automated results are reported separately. No participant counts or quotas.

#### 4. File ownership and shared-file write order

F23 touches: `src/gui/quick_start_wizard.cpp`, `src/gui/export_assistant_dialog.cpp`, `src/gui/level_presenter.cpp`,
`src/gui/studio_shell.cpp` (task actions, labels, focus order), `src/shell/responsive.*` (critical controls, layout
rules), the UI parts of `src/shell/inspector.cpp`, `src/gui/mainwindow.cpp` except `regenerateSelection`
(:1668-1684, F14) and except the export functions until F11/F22 land, accessibility tests in `tests/gui/` (new task
journey tests; extensions to the gate, layout and naming tests).

Shared files and order:
- `src/gui/mainwindow.cpp`: F14 first (regenerateSelection only), then F13 if it adds a findings hook, then F23 last
  for the rest of the UI. F11/F22 do not edit it.
- `src/shell/inspector.cpp` / `include/midigenesis/shell/inspector.h`: F13 first (data and findings display), F23
  after (layout, names, focus).
- `src/export/package.cpp`, `production_midi.cpp`: F23 does not edit them; it consumes F11's options (replace consent)
  and F22's checklist text through the dialog.
- Export dialog wiring: after F11 (consent option) and F22 (checklist), F23 updates
  `export_assistant_dialog.cpp` and the mainwindow export actions.
- `src/orchestration/variant_jobs.cpp` is F14/F20; F23 does not edit it.

#### 5. Predecessors

F20 (audition, alternatives), F13 (findings in the inspector), F14 (scoped regeneration and stale revision refusal),
F22 early (export checklist and fallback), F11 (export consent). The keyboard-journey catalogue doc move is F07/F43.

#### 6. Independent oracle and test plan

- AC01/AC02 automated part: offscreen key-only journeys with temporary workspaces; the resulting MIDI read with the
  independent SMF oracle (tests/oracles/fileformat) to check the hook's notes are exact and locked notes unchanged.
- AC03: focus traversal and naming scan on every control a task path uses; focus loss case (dialog closes, focus
  returns to the invoking control).
- AC04: responsive layout at the small window and large font; critical controls visible and not clipped.
- AC05: fault injection (invalid brief JSON, export folder read-only, disk full through F08's hook): message names
  cause and action; project hash unchanged; provider mock records zero sends.
- AC06: before/after note lists of the selection computed by the oracle, not by the UI; locks compared.
- Human parts: recorded observation sheets with files and times; "not run" when nobody ran them.

#### 7. Risks

- mainwindow.cpp and studio_shell.cpp are large and shared; small scoped edits and the write order above avoid
  conflicts.
- Removing a step can remove a professional's shortcut; keep every action in the command palette and menus.
- Human evidence is easy to overstate; label automated vs manual results.
- Two shells (classic window and Studio 2.0) double the test work; F23 should ask whether the classic window stays
  (open question 1).

#### 8. Proposed MG groupings

1. **Task-path audit and redundant-step removal**: audit tables, first-song path with audition/export in Compose
   (AC01 automated part).
2. **Develop-idea path**: import, lock, accompany, accept/undo scope display and stale-revision message (AC02).
3. **Keyboard and layout extensions**: task-path keyboard journeys, focus-loss cases, small window and large font
   (AC03, AC04).
4. **Recovery messages**: invalid brief and export failure with cause/action, project intact, no resend (AC05).
5. **Plain control and human task sessions**: the approved "more space" control with note diff (only after owner
   approval), and the recorded owner task sessions (AC06, AC01/AC02 human parts, R8F12-AC06).

#### 9. Open questions (recommended default)

1. Keep both shells (classic window and Studio 2.0) for Round 8? Default: keep both; F23 changes Studio 2.0 first and
   keeps the classic window working, not improved.
2. Which plain-language control does the owner approve first? Default: "more space" on the selected bars, mapped to an
   existing density option, shown with a note diff.
3. Small-window size for the layout test? Default: 1024x640 logical at scale 1.
4. Assistive tech: run Narrator once with the owner, or report "not run"? Default: report "not run" unless the owner
   runs it.
5. Should audition and export be reachable at Simple level from Compose? Default: yes, as two visible actions.

### R8F31 planning note: hybrid experiment disposition and selective native behavior migration

Status: static planning only (no MG ids, no runs). Branch round8/plan-f27-f06. The 42 entries, their Python step
lists, mg_evidence entry code and the frozen bin-root are RC1 run inputs: nothing changes before X06. This note
proposes defaults; research approves each row.

#### 1. Scope

R8F31 (phase 2B/5; entry 02, 03 reader seam, 46 foundation, 33/34 as needed; owner/reviewer research/evidence and
QA): inventory the 42 registered entries; keep only behavior a new corpus or study consumes; preserve attempt
lineage, artifact hash, E08 kill/restart, E17/E43 call config/program, E42 pair fields, W17 version checks and the
E51/E52 oracle consumers; retire the rest with id, last reachable commit, manifest, build and artifact refs and a
one-line reason; unchanged methods prove parity, changed methods are explicit redesigns. Historical findings (E31
B=C, E39 raw table, E44/E59 differences) stay in Git; no live redo.
Also owned here (lead, per the slot-5 planner): E41's disposition. F13 owns the metric relations E41 checks.

Acceptance references: R8F31-AC01 family coverage (every id mapped; missing blocks retirement), AC02 step loops
(E06/E17/E29 failed iteration retained), AC03 call provenance (E17/E43 config/program mismatch refused), AC04 pair
fields (E42 named refusal), AC05 by construction (E31 B=C per approved rule), AC06 recovery (E08 kill, no
duplicate send).

#### 2. Current facts

- 42 entries, each in three places: scripts/experiments/eNN/analysis.py (step list, run by run_experiment.py),
  tools/evidence/entries/eNN.cpp (native analysis, `mg_evidence entry analyze`), tests (tests/r6/eNN/ old harness
  and/or r7_equiv harness, tests/evidence/entries/m3..m8). Ids: E01-E11 (no E12), E13-E15, E17, E26, E29, E31,
  E32, E34-E36, E39, E41-E44, E46-E52, E56-E60, E63-E65.
- Registration still parses Markdown headings (tools/evidence/experiments.cpp:32-37) and hashes the scripts tree
  (:57-93); entry list also in scripts/experiments/frozen.json and evidence_registry.json.
- Equivalence records: docs/lab/engineering/rounds/round7/equivalence/*.md per entry (e.g. e51.md, e56.md, e57.md),
  runner-slim.md, equivalence-report.md.
- E43 and E63 are not run in RC1 (holdout_sealed); their disposition must never open the holdout.
- MG-965 residual list tests/governance/r7/thin_wrappers_retained.txt keeps the eNN/*.py whole-file until this
  feature.

#### 3. Disposition method

For each entry, one row in the shared catalog TSV (F24/F27 audit file), columns: entry id, question, RC1 status
(run / not_run / sealed), consumers (new corpus, next study, F46 kit operation, release rule, none), invariants
kept (list), retained native tests, last reachable commit + manifest sha256 + build record + artifact path in
MidiGenesis-out, disposition (retain-as-kit-operation | retain-invariant-tests-only | retire), redesign notes,
research approval, date.

Retire means: delete eNN/analysis.py, the entry-only C++ and old harnesses after (a) the row is approved, (b) the
historical refs resolve (`git cat-file -e`, manifest hash), (c) retained invariants have native tests with planted
negatives, (d) no consumer reads the entry (reader migration via F02).

#### 4. Proposed defaults (research decides)

| Entry | Subject | Default | Kept invariants / reason |
|---|---|---|---|
| E01 | local determinism, /fp ablation | retain-invariant-tests-only | determinism of notes per seed (fits F27-AC06 FP checks) |
| E02 | plan ablation suite | retire | historical; runner_slim comparison done |
| E03 | parameter adherence | retain-as-kit-operation | adherence check reusable by F46/F19 |
| E04 | detector calibration | retain-invariant-tests-only | small motif-retrieval positives/negatives, AUC ties, refusal (plan §4.3) |
| E05 | validator error rates | retain-invariant-tests-only | validator negatives |
| E06 | edit contracts, several principals | retain-invariant-tests-only | AC02 step loop failure retained |
| E07 | MIDI export roundtrip | retain-as-kit-operation | export roundtrip with F11 reader |
| E08 | kill and recover | retain-invariant-tests-only | AC06 real kill/restart, no duplicate send |
| E09 | seed variance of metrics | retire | historical |
| E10 | composite exploitation probe | retire | composite score not used in Round 8 |
| E11 | selection comparison, missingness | retire | historical; missingness rule kept in kit records |
| E13 | telemetry and stored attempts | retire | historical mining |
| E14 | mocked provider fault grid | retain-invariant-tests-only | fault classes for F39 |
| E15 | canary egress | retain-invariant-tests-only | real-binary egress guard, poller, catalog no-send (plan §4.3) |
| E17 | seam baseline | retain-invariant-tests-only | AC02 loop, AC03 call config/program refusal |
| E26 | end-to-end rerun reproducibility | retain-as-kit-operation | bundle census and lineage (F46 KIT-03) |
| E29 | loop vs best-of-N | retire | AC02 loop failure test kept; comparison historical |
| E31 | album coherence | retire | AC05 B=C rule test kept; result unchanged in Git |
| E32 | near-duplicate guard | retain-as-kit-operation | duplicate check used by F20 diversity |
| E34 | injection containment | retain-invariant-tests-only | safety negatives (F39) |
| E35 | schema fuzz rejection | retain-invariant-tests-only | fuzz negatives (F10) |
| E36 | tool-safety census | retain-invariant-tests-only | tool limits negatives |
| E39 | specification curve | retire | raw table preserved in Git |
| E41 | metamorphic census | retain-invariant-tests-only (see 4.1) | metamorphic relations move to F13 |
| E42 | brief paraphrase robustness | retain-invariant-tests-only | AC04 pair field refusal |
| E43 | known-groups sensitivity (sealed) | retire without run | not run; never open holdout |
| E44 | effective number of metrics | retire | differences preserved |
| E46 | performance scaling | retire | F27 measurement replaces it |
| E47 | critique counterfactual recall | research decides | critique features may return |
| E48 | critique checker validity | research decides | corpus.py E48 pin |
| E49 | MGL grammar fuzz | retain-invariant-tests-only | parser fuzz negatives (F10) |
| E50 | diagnostic fix effectiveness | research decides | inspector work in F13 |
| E51 | theory-checker precision | retain-invariant-tests-only | oracle boundary with F34 |
| E52 | key estimation accuracy | retain-invariant-tests-only | oracle boundary with F34 |
| E56 | re-analysis MG-286 arms | retire | historical |
| E57 | LLM plan vs parser-only | retire | historical |
| E58 | recorded-plan re-analysis | retire | historical |
| E59 | trivial-generator controls | retain-as-kit-operation | negative-control baselines for release rule |
| E60 | stale-base refusal | retain-invariant-tests-only | F14 stale revision refusal |
| E63 | held-out phrasings (sealed) | retire without run | not run; never open holdout |
| E64 | metric null control | retain-invariant-tests-only | null control cases for F13 |
| E65 | adherence over genre presets | retain-as-kit-operation | genre preset adherence for F19 |

Totals of the defaults: retain-as-kit-operation 6, retain-invariant-tests-only 18, retire 15 (two of them sealed and not run), research decides 3
(counts move with research decisions; no target count).

4.1 E41. The entry checks metamorphic relations of metrics, engines and analyzers. Proposal: F31 owns the entry
row, retirement of scripts/experiments/e41, tools/evidence/entries/e41.cpp and the old harnesses
(tests/r6/e41/test_e41.py, test_e41_entry.py); F13 owns the relation definitions and their native tests. The row
closes only when each relation E41 checks has an F13 test (or a research reason to drop it).

#### 5. File ownership

F31 touches: scripts/experiments/eNN/, tools/evidence/entries/, tests/r6/eNN/, tests/evidence/entries/m*,
frozen.json and evidence_registry.json entries, the catalog rows for entries. Not: kit code (F46), oracles
(F33/F34), metric relations (F13), runner wrappers (F35), CMake tiers (F27).

#### 6. Test plan

AC01 crosswalk check: a CTest reads the catalog and fails if any of the 42 ids lacks a row, a disposition or a
research approval for a retired row. AC02-AC06 as native tests on dev, synthetic and planted inputs only (no
recorded paid outputs replayed as new evidence, no holdout). Historical refs verified by `git cat-file -e` and
manifest sha256 in the same test.

#### 7. Risks and open questions

- Risk: retiring an entry whose code is shared (support units). Mitigation: link-level census in F05.
- Q1: Where do the historical refs live after retirement? Default: the catalog row plus the commit; no archive
  folder (owner no-archives rule).
- Q2: Do retained kit operations keep the E-id? Default no: new operation ids, with the E-id as provenance.

### R8F35 planning note: native Python closure and retirement

Status: static planning only (no MG ids, no runs). Branch round8/plan-f27-f06. The full per-file inventory is
F35-python-inventory.tsv beside this note (one row per tracked .py file, 266 rows, .specify excluded as Spec Kit;
out/ not searched). Every file under scripts/experiments is a frozen RC1 run input: no change before X06.

#### 1. Scope

R8F35 (phase 5; entry 31, 33, 34, 46, early 27, 36; owner/reviewer engineering, research, QA): per-script census
(active native, approved exception, retired); MG-965 T007-T009, T013, T018 actual status; convert residual
harnesses and the e81-87/e90-97/planted_e93 cases only if active, with hand expected values, no blind port; paper
v1 native stats only if active; remove Python wrappers, scripts, old exemptions and CI/env coupling once no
consumer remains. Only exceptions: Spec Kit and the host-required Ableton script; the REAPER Lua host script is
allowed separately.
Owner direction (2026-12-07, Round 8 all C++): all Python moves to C++ except Spec Kit, including research
docs/lab tools and oracles. This supersedes the earlier "citations.py stays Python" (owner Q5) and "stats.py
unchanged" (owner Q1) residuals for Round 8; the old rules still hold until each replacement is proven.

Acceptance references: R8F35-AC01 census, AC02 residual test (no deletion while imported), AC03 paper v1
(differences are findings, history untouched), AC04 no-Python (planted active .py fails policy), AC05 exceptions
(narrow scope; stale or new exemption fails), AC06 retirement (refs reachable, assertions kept).

#### 2. Census summary (from F35-python-inventory.tsv)

266 tracked Python files outside .specify (6 Spec Kit files there). By family:

| Family | Files | Owner | Default path |
|---|---|---|---|
| A runner wrappers (run_experiment, studio, evidence, freeze) | 4 | F35 | retire after X06; mg_evidence run/op/freeze already C++ (MG-963/964) |
| B entry step lists (scripts/experiments/eNN/analysis.py) | 42 | F31 | per-entry disposition; native entries exist |
| C oracles, loaders, readers (stats, theory_reference x2, validity, corpus, smf) | 6 | F33/F34/F35 | independent native oracles; studio corpus/smf exist |
| D test harnesses and helpers under tests/ | 138 | F24/F27/F31/F33/F35 | historical parity -> extended then retire; active checks -> C++ or cmake -P |
| E research and citation tools (docs/lab, specs/rp-158, scripts/experiments/citations.py) | 75 | F36 (research) | keep minimal native citation check, retire one-offs |
| X approved exception (Ableton MidiGenesisCheck/__init__.py) | 1 | F07 | keep, move to tools/daw/ableton |

Totals 4 + 42 + 6 + 138 + 75 + 1 = 266. D splits into historical parity 34, runner/pipeline 32, old entry
harness 28, planted analyses 19, stats tests 10 and 15 smaller rows (paper tests, residuals, reference values,
independent workspace oracles, fixture builders, pin generator).

CMake/CI coupling: find_package(Python3) in tests/core/CMakeLists.txt:166, tests/governance/CMakeLists.txt:7,
tests/mcp/CMakeLists.txt:64; Python3_EXECUTABLE used in tests/r6 (20 files), tests/evidence (8) and 9 other test
files; root CMakeLists.txt:104-106 sets PYTHONDONTWRITEBYTECODE for every test. Workflows reference no .py
directly. Exemption list: tests/governance/r7/thin_wrappers_retained.txt (MG-961/965).

#### 3. MG-965 status found (static)

- T007 "Delete scripts/experiments/smf.py" is ticked [X] in specs/965-mg-965-remove-duplicated-experiment-python/
  tasks.md:24, but scripts/experiments/smf.py (149 lines) is still tracked. Check whether a later commit restored it
  for an oracle export, or the tick is wrong; record the answer in the census row before deleting.
- T008 (validity.py moved sections) ticked [X] at :25, while thin_wrappers_retained.txt says "T008 open"; same check.
- T009 (freeze.py) ticked [x] at :26; the retained list says "T009 parked" (freeze.py protected, sha256 in
  docs/lab/engineering/rounds/round7/equivalence/removal.md).
- T013 ticked (removal.md filled); T018 ticked (whole-file residuals narrowed).
- Amendment 003 (owner option A): run_experiment.py and studio.py stay whole-file until "the post-runs Round 8
  feature" = this feature.
These ticks are on a gated spec; F35 never edits that specs/ folder. Corrections go in the F35 spec and catalog.

#### 4. Order of work

1. After X06: confirm no registered or paid run still needs the Python wrappers (operator contract version after
   X06; the paid program split in F39/F27-C).
2. F31 dispositions remove family B row by row.
3. F33/F34 land the independent oracles; then stats.py, theory_reference, validity checks and their tests retire.
4. Family D: historical parity harnesses move to the extended tier (F27) and retire with the old side; active
   checks convert to C++ tests or cmake -P scripts with hand expected values.
5. Family A deleted last among scripts/experiments; then find_package(Python3) and PYTHONDONTWRITEBYTECODE go,
   except the Spec Kit and Ableton paths.
6. Policy test: a CTest fails if any tracked .py exists outside .specify/ and the Ableton path, or if any test
   command line names a Python interpreter (R8F35-AC04, AC05).

#### 5. Equivalence evidence each move needs (dev, synthetic and planted inputs only)

- Runner wrappers: on a planted root, the mg_evidence path with Python absent from PATH writes the same manifest,
  journal and result bytes as the Round 7 equivalence logs record; a planted analysis.py call fails policy.
- Entry step lists: the R7 equivalence report for the entry plus a rerun of the native entry on its dev/synthetic
  fixture; retired entries keep last commit and manifest sha256.
- Oracles: independent goldens (hand/published) pass on both old and new before removal; planted wrong values and
  tie/step errors caught; no product code produces expected values.
- Loaders/readers (corpus, smf): equal counts, ids and sha256 on synthetic corpora; equal SMF event lists on dev
  MIDI fixtures; malformed input refused by both.
- Test harnesses: one audit row per test; every mapped assertion has a native case with a planted negative.
- Independent workspace oracles (tests/scripts): same fault points and verdicts on planted cases from a separate
  C++ program that does not link the product (independence guard as in cmake/OracleIndependence.cmake).

#### 6. File ownership

F35 touches: scripts/experiments/{run_experiment,studio,evidence,freeze,corpus,smf}.py and the JSON registries
beside them, tests/governance/r7/thin_wrappers_* , Python-coupled CMake lines in tests/*/CMakeLists.txt (with F27
for tests/CMakeLists.txt), root CMakeLists.txt:104-106 (with F27), tests/scripts/, tests/r6/runner,
tests/r6/r7, tests/r6/pipeline, tests/r6/process, tests/r6/release, tests/evidence oracles, the no-Python policy
test. Not: eNN step lists and entry harnesses (F31), stats/theory (F33/F34), docs/lab research tools (F36 with
research), Spec Kit, Ableton script move (F07).

#### 7. Risks and open questions

- Deleting an oracle before the independent one is proven: blocked by AC06 sign-off.
- Hidden callers (docs commands, operator runbooks, CI): census greps docs and workflows; runbooks change with the
  operator contract after X06.
- Q1: the tests/scripts SQLite oracle uses Python's sqlite3. A C++ port linked to the same SQLite as the product
  (Qt's) would not be independent. Default: a separate oracle program with its own SQLite source build or plain
  file-level checks of the committed state; research approves the independence argument.
- Q2: Python wanted for research notebooks after Round 8? Default no; owner rule is all C++ except Spec Kit.

### R8F36 planning note: minimal native offline citation and source checks

Status: static planning only (no MG ids, no runs, no network). Branch round8/plan-f27-f06. docs/lab/paper and the
other docs/lab research folders are research-owned: engineering builds the native check, research decides which
of its tools retire. No change to docs/lab/paper/* from engineering. `evidence.py release pins` and the citation
test are RC1-era inputs; nothing changes before X06.

#### 1. Scope

R8F36 (phase 5; entry 08, 31, 33; owner/reviewer research utilities): keep only a useful offline citation/source
check for the two remaining research documents (after F43's pruning); reuse structured source refs and existing
stats/table output where consumed; no manuscript framework. Census citations.py, build_sources, integrate,
reread, X1-X8, cookbook, params, songs, ep-pilot, p1; retire unused one-offs with refs; fold active behavior into
the F46 kit or workspace export, not a port quota.
Exit: offline checks for valid/missing refs and privacy, deterministic needed output, caller disposition; no
automatic publication, no network dependency.

Acceptance references: R8F36-AC01 citation (source-specific issue, no network), AC02 table (hand dataset with
null/failure, deterministic denominators), AC03 claim mapping (missing source flagged), AC04 active use (port if
active, retire if not), AC05 privacy (no private locator exposed), AC06 stats (historical fixture vs native,
no altered result).

#### 2. Current facts

- scripts/experiments/citations.py (493 lines, MG-663): offline, read-only. Checks `recount` (links per reason in
  evidence/literature/C##.json and review-*.json, counting rule loaded by path from docs/lab/paper/tools/
  integrate.py), `cache_hashes` (sha256 of cached PDFs; absent cache is "cache absent", not a failure) and `keys`
  (every DOI, arXiv id and [@key] in manuscript.md resolves to bibliography.bib and sources.json). Schema
  mg.r6.citation_integrity/1; exit codes 0/1/2/3/4. Registered by tests/r6/paper/citations/citations.cmake:2-5
  with tests/r6/paper/citations/test_citations.py (493 lines, planted roots).
- docs/lab/paper/tools: build_sources.py 769 (writes sources.json/csv and SOURCES.md; resolves PDF URLs, one path
  uses OpenAlex/arXiv over the network), integrate.py 500 (merge worker and review files; holds the counting
  rule), reread_audit.py 534 (offline), citation_health.py 341, downloads.py 300 and oa.py 300 (network, metered
  OpenAlex), test_integrate_redteam.py 45.
- docs/lab/paper/exp: X1-X8 paper v1 experiments and analyses (14 files: x12_run/analyze, x3_run, x4_run,
  x567_run, x8_run/analyze, posthoc_*, stats.py 133, briefs.py, common.py).
- Lab one-offs: cookbook (3), params (3), songs (2), songs2 (3), ep-pilot/build.py, p1/extract.py,
  mg621-sentence (2), keep_songs.py; Round 6 renderers docs/lab/round6/tools (20); RP studies
  docs/lab/eng-support/tools (15). Full rows in F35-python-inventory.tsv.
- The structured inputs a native check can read: bibliography.bib, sources.json, evidence/literature/C##.json,
  review-*.json, manuscript.md citation keys.

#### 3. Proposed design

One native command, offline, in the research-tools build (F27-C): `mg_evidence sources check` (verb chosen after
the F46 runner inventory), reading structured files only:
- keys: every citation key/DOI/arXiv id in the listed documents resolves to one source record; unknown, duplicate
  or unreferenced records are named per source (AC01, AC03).
- recount: the counting rule becomes a small documented data table (not code loaded from integrate.py by path).
- cache: sha256 of cached files when present; absent cache is reported, never a failure, never a download.
- privacy: a public summary never prints private locators (MidiGenesis-out paths, local absolute paths, tokens);
  planted secret and private path are blocked (AC05).
- table: if a remaining document needs result tables, reuse mg_evidence tables/claims (existing C++) with the
  independent stats oracle (F33) for any recomputation; denominators include failures (AC02, AC06).
No network module is linked; the transport spy (F39) shows zero attempts.

Disposition defaults (research decides):
- Fold into the native check: citations.py, the counting rule of integrate.py, the key/cache parts of
  build_sources.py, reread_audit.py if still used.
- Retire (network, F38 deferred): downloads.py, oa.py, the URL-resolution part of build_sources.py.
- Retire with refs: X1-X8 (paper v1; AC06 compare only if an active consumer needs a number), Round 6 renderers,
  RP studies, archive helper, specs/rp-158 checker.
- Re-express as F46 data-only definitions if research still needs the comparison: cookbook/params sweeps,
  songs/songs2 builders, ep-pilot, mg621-sentence; else retire. keep_songs.py behavior already exists in the
  experiment index rule (out/experiments index.csv).

#### 4. File ownership

F36 touches: new native sources for the check (under tools/evidence or the F09 path), its tests on planted
roots (replacing tests/r6/paper/citations/test_citations.py when proven), scripts/experiments/citations.py
deletion after proof. Research touches docs/lab/** tools and their retirement commits. Not: F33 stats, F46 kit,
F43 document pruning.

#### 5. Equivalence evidence (dev, synthetic and planted inputs only)

- Planted paper roots of tests/r6/paper/citations: the native check gives the same finding set (by source id and
  reason) and the same exit class as citations.py; one planted missing key, one duplicate, one hash mismatch, one
  absent cache.
- Recount on a synthetic literature folder: same per-reason counts as integrate.py's rule.
- Privacy: planted token and private path absent from the public summary.
- No network: transport spy zero; no network library in the link (link check like OracleIndependence.cmake).

#### 6. Risks and open questions

- Q1: Which two research documents remain after F43? Default: manuscript.md and its source register; research
  confirms.
- Q2: Keep cache_hashes at all? Default yes, report-only.
- Q3: Does research still need build_sources.py to regenerate sources.json? Default: native check reads it; the
  register is edited as data, regeneration retires with the network path.
- Risk: changing the counting rule silently. Mitigation: rule as data with a golden recount on a synthetic folder.

### R8F40 planning note: reliability, recovery, security and portability (slot-2)

Static planning only. No MG ids, no bind, no Spec Kit, no builds or test runs. Branch `round8/plan-g1-census`, input
revision `e2e2415c6`. Test names come from the F05 census.

#### 1. Scope

Plan handle R8F40 (§6), §8 row "Security/reliability", §4 (RAII, bounded inputs, fail closed). Phase 6. Entry: F09,
F14, F22, F24, F27, F35, F39. Owner/reviewer: platform and independent QA.

Acceptance references:
- **R8F40-AC01** Crash save: kill during workspace write; restart; last accepted revision intact; no partial commit.
- **R8F40-AC02** Concurrency: two proposals on one revision accepted at once; one wins, stale refused, no data race,
  no lost user edit.
- **R8F40-AC03** Disk full: artifact write fails; clear error, old file intact, no success record.
- **R8F40-AC04** Path: symlink/traversal and Unicode names on import/export; allowed root respected; no parent scan.
- **R8F40-AC05** Sanitizers: representative parser/generator/workspace stress under supported sanitizers; unavailable
  ones explicitly noted.
- **R8F40-AC06** Platform: exact candidate on declared toolchains; correct platform differences and runtime info; no
  cross-host exact claim beyond the contract.

Exit (§6): no unresolved critical security/integrity defect, actual sanitizer/host scope and limitations, fault and
process tests preserved. Also in scope by text: process cleanup, malformed MIDI/MGL, dependency/license review and a
beginner walkthrough.

#### 2. Current facts (file:line at e2e2415c6)

- **Much already exists; F40 is mostly an audit and gap fill.** Existing fault/recovery tests: core.workspace_atomic_
  standalone, core.workspace_disk_fault_standalone, core.workspace_durability_standalone, core.workspace_recovery_
  standalone, core.workspace_restore_standalone, core.fault_autosave_uncertain_standalone, governance.r6_journal_atomic,
  governance.r6_journal_kill_points (+ shards 2-4), governance.workspace_fault_oracle, test_workspace_powerloss,
  test_workspace_crash, test_workspace_disk_faults, test_workspace_lock, test_studio_disk_fault, test_studio_recovery,
  test_crash_{before_dispatch,after_dispatch,after_candidate,during_approval,during_manual_edit},
  test_fault_{archive_portability,consent_race,corruption,disk_access,edit_race}. Fuzz/robustness: cli.mgl_fuzz_*,
  core.r6_mgl_grammar_fuzz (+coverage, planted), core.r6_schema_fuzz, core.engine_robustness, test_mcp_fuzz,
  test_mgl_robustness, cli.r6_toolsafety_fuzz.
- **Stale revision refusal** exists: `ws.service.stale` (`src/workspace/autosave.cpp:40,154,266`), album stale bases
  (`src/workspace/album_store.cpp:107-120`).
- **Atomic writes, two helpers plus local copies.** `writeTextAtomic` (`include/midigenesis/core/project.h:32`,
  `src/core/project.cpp:105-140`) writes `<target>.tmp`, `flush()`, optional backup, `fs::rename`; no
  FlushFileBuffers/fsync, so a power loss after rename may still lose data on some file systems. `writeFileAtomic`
  (`include/midigenesis/midi/smf.h:139`). Other `.tmp` writers: `src/ai/key_ring.cpp`, `src/export/package.cpp`,
  `src/export/visual.cpp`, `src/orchestration/candidate_export.cpp`, `src/platform/platform.cpp`. F08 owns their
  consolidation (F08 note on `round8/plan-f07-f08` §4, R8F08-AC02); F40 tests the faults through them.
- **Bounded SMF reader:** `include/midigenesis/midi/smf.h:38-39` (64 MiB, 256 tracks) and refusals in
  `src/midi/smf.cpp:59-121` (size, tracks, truncated chunk, tick overflow, events, meta/SysEx size); `:742` file size.
- **Path handling:** archive import refuses `.`/`..` components (`src/workspace/archive_import.cpp:98`); archive and
  container refuse symlinks and existing targets (`src/workspace/archive.cpp:147,231,240`,
  `src/workspace/archive_container.cpp:85,205,286`). `safeFileName` (`src/export/package.cpp:122-143`) deletes `..`,
  replaces reserved characters, prefixes Windows device names with `_` and cuts at 100 **bytes** (`s.resize(100)`),
  which can split a UTF-8 character; `src/composer/quickstart.cpp:35` has its own `reservedDeviceName` rule. Two name
  rules (corrected 2026-12-09 by the fault map: device names are handled; the UTF-8 cut stands).
- **Sanitizers:** none. No `-fsanitize`/`/fsanitize` in `CMakeLists.txt`, `cmake/` or `.github/workflows/*.yml`.
  linux-ci runs on ubuntu-latest with GCC and Qt 6.8 (`.github/workflows/linux-ci.yml:38,114`); macos-ci exists.
- **Process cleanup:** `tools/job_run` (kill-on-close job object; governance.job_run), temp_leak suite
  (governance.temp_leak). **License/dependency:** governance.sbom, governance.qt_attribution, governance.distribution.
  **Walkthrough:** governance.owner_walkthrough(+negative), docs.r6_operator_desktop_walkthrough.
- **Platforms:** Windows of record; Linux and macOS development platforms (constitution 2.3.0 principle I);
  windows_only label + MG_SKIP_REASON on 19 tests (census).

#### 3. Proposed design

1. **Fault map first (all ACs).** One table in the spec: each AC and each risk named in the handle → existing tests
   that cover it (from the census rows), the protected invariant, and the gap. Only gaps get new tests. No rewrite of
   working fault tests (F24 decides where they live).
2. **Expected gaps to fill (to confirm in the map):**
   - AC01: durability after rename (fsync/FlushFileBuffers on file and, on POSIX, the directory). Request the change
     from F08 (owner of the helper); F40 adds a kill-at-each-step test with the existing kill-point harness.
   - AC02: two concurrent accepts from two processes on the same revision (existing tests are mostly in-process);
     plus a TSan run of the in-process case where supported.
   - AC03: disk-full / permission failure for every export writer (package, visual, candidate export, production
     MIDI), not only the workspace. Fault injection through the F08 write seam (a test hook that fails the Nth write).
   - AC04: one shared name/path rule (Unicode cut at a character boundary, trailing dot/space, long
     paths, symlink and junction targets, `..`). Fixtures with Unicode and planted symlinks; never scans a parent.
     The shared rule lives in F08's utilities; F40 owns the tests.
   - Malformed MIDI/MGL: keep the fuzz tests; add a small corpus of hand-made malformed SMF files (truncated, giant
     length, running status at start) checked against the refusal codes above.
3. **Sanitizers (AC05).** Opt-in only: ASan + UBSan on linux-gcc/clang Debug in CI for core + workspace + parsers;
   TSan for the workspace concurrency test; MSVC `/fsanitize=address` as a manual Windows job if it works with Qt.
   Report per sanitizer: run / not supported / not run, with logs. The CMake option and CI jobs are F27 files: F40
   writes the requirement and the suppressions list policy (empty by default; every suppression needs a reason).
4. **Platform matrix (AC06).** Exact candidate SHA on Windows MSVC, Linux GCC and Clang, macOS AppleClang: build,
   required tests, runtime info (compiler, Qt, CRT/glibc, OS). Differences declared (windows_only list), no claim of
   byte-identical output across hosts except where the contract says so.
5. **Dependency/license review and walkthrough.** Rerun existing sbom/qt_attribution/distribution checks on the
   candidate; a beginner walkthrough by someone other than the author, recorded as observed or "not evaluated".

#### 4. File ownership

F40 owns: new `tests/reliability/` (fault map fixtures, kill/disk-full/path/concurrency tests, malformed SMF corpus),
a sanitizer suppressions file (if any) and the F40 spec. Requests, not edits: atomic write + fsync + name rule (F08:
`src/core/project.cpp`, `src/platform/**`, `src/midi/smf.cpp` I/O), sanitizer option and CI jobs (F27: CMakeLists,
presets, workflows), parser bounds (F10), consent/no-send (F39), DAW host matrix (F22). Does not touch generators,
UI, ledger or frozen records.

#### 5. Predecessors

F08 (shared write/path helpers), F09 (layout), F14 (transactional edit), F22 (DAW matrix), F24 (test taxonomy;
fault tests stay separate processes), F27 (sanitizer jobs, platform presets), F35 (native closure), F39 (no-send).
F40 is late (phase 6) by design; the fault map can be drafted earlier from the census.

#### 6. Independent oracle and tests

- Fault cases use real processes and real kills (no in-process fakes for kill/restart), hash of the last accepted
  revision computed before the fault by the test, not by the product.
- Path cases: hand-written expected verdicts per name (allowed / refused + code).
- Sanitizer evidence: CI logs; a planted use-after-free in a test-only target proves the job catches errors.
- Independent QA reviewer signs the fault map (not the author).

#### 7. Risks

- Sanitizers with Qt and MSVC may be noisy or unsupported: report as limits, do not suppress silently.
- fsync adds latency to autosave: measure with F06 samples before and after.
- Overlap with F08/F10/F27 files: requests only; one writer per path.

#### 8. Open questions (recommended default)

1. Durable rename (fsync) for every atomic write or only workspace/project saves? Default: workspace, project and
   export pack; caches excluded.
2. Windows ASan in CI? Default: no, manual job only; Linux ASan/UBSan/TSan in CI.
3. Is a junction treated like a symlink? Default: yes, refused at import/export roots.

#### 9. Proposed grouping

- **F40-A fault map and gaps:** AC01, AC02, AC03 tests + malformed SMF corpus (with F08 requests).
- **F40-B paths and names:** AC04 tests and the shared rule request (Unicode cut, links, one rule for both callers).
- **F40-C sanitizers and platform:** AC05, AC06 matrix, dependency/license rerun, beginner walkthrough.

### R8F40-A fault map (temporary planning data, folds into the F40 spec)

Static, doc-only. Input revision `e2e2415c6` (round8/integ); registrations from the F05 census
(`census/test-census.csv`, VS/Ninja Release lists). No configure, build or test run was done for this map. "Asserts"
is taken from each test source's header comment and a reading of its cases; a reviewer must confirm each row before
it counts as evidence.

Acceptance cases (master plan §6.2): AC01 crash save, AC02 concurrency, AC03 disk full, AC04 path/symlink/Unicode,
AC05 sanitizers, AC06 platform. Two extra rows from the handle text: **MAL** (malformed MIDI/MGL/JSON input) and
**PROC** (process cleanup).

Registration notes: Qt tests are added by `mg_add_qtest` at `tests/qt/CMakeLists.txt:12`; the column gives the list
line that names the test. `R` = RUN_SERIAL. All runners and sources were resolved through the CMake file API.

#### 1. Map of existing tests

##### Workspace commit, crash and recovery (AC01, some AC02)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| core.workspace_atomic_standalone | tests/workspace/CMakeLists.txt:157 | tests/core_standalone/workspace_atomic_check.cpp | Memory store: approval stores version, head move, decision and proposal together; every refusal (stale token, lock violation, oversized rationale, agent approval) stores nothing; injected commit failure leaves no decision, proposal pending | AC01, AC02 |
| test_workspace_atomic | tests/qt/CMakeLists.txt:63 | tests/workspace_qt/test_workspace_atomic.cpp | Same on real SQLite with foreign keys; fault before COMMIT and after decision insert leave no decision/revision; survives reopen | AC01 |
| governance.workspace_fault_oracle | tests/qt/CMakeLists.txt:76 | tests/scripts/test_workspace_fault_oracle.py (Python) | Independent all-or-nothing oracle: fault injected at each statement of the approval commit | AC01 |
| test_workspace_crash | tests/qt/CMakeLists.txt:69 | tests/workspace_qt/test_workspace_crash.cpp | Child process stopped at exact points and killed (TerminateProcess); reopen shows receipt/candidate with the hashes the child reported, or nothing | AC01 |
| test_workspace_powerloss (R) | tests/workspace_saving.cmake:73 | tests/workspace_qt/test_workspace_powerloss.cpp | Child terminates itself before and after every statement of the third save's transaction; each ACKed version survives, no partial version | AC01 |
| test_workspace_durability | tests/qt/CMakeLists.txt:60 | tests/workspace_qt/test_workspace_durability.cpp | Effective SQLite durability modes recorded and read back; read-only opens write nothing; in-memory target refused; WAL refusal opens only as explicit recorded fallback; no path in messages | AC01 |
| core.workspace_durability_standalone | tests/workspace/CMakeLists.txt:150 | tests/core_standalone/workspace_durability_check.cpp | Save tracker is "saving" (never "saved") at commit; injected commit failure leaves tracker failed and head unchanged | AC01 |
| core.fault_autosave_uncertain_standalone | tests/fault_storage.cmake:9 | tests/core_standalone/fault_autosave_uncertain_check.cpp | Commit published but reported failed: never "saved" before confirmation; retry confirms without a second version; other writer's head still refused as stale | AC01, AC02 |
| core.workspace_recovery_standalone | tests/workspace_saving.cmake:60 | tests/core_standalone/workspace_recovery_check.cpp | Dirty/clean classification after simulated stop; scan writes nothing; recover marks dispatched attempt uncertain, keeps score/drafts/proposals, sends nothing; read-only refuses recover | AC01 |
| test_studio_recovery (R) | tests/qt/CMakeLists.txt:190 | tests/gui/test_studio_recovery.cpp | Studio reopen after simulated stop: recover shows same score/drafts/proposal; read-only open leaves file byte-identical; export of recovered state | AC01 |
| test_crash_before_dispatch (R) | tests/fault_injection.cmake:27 | tests/fault/test_crash_before_dispatch.cpp | Provider request killed at intent, dispatch mark, before transport; reopen shows exact state, nothing resent | AC01 |
| test_crash_after_dispatch (R) | tests/fault_injection.cmake:34 | tests/fault/test_crash_after_dispatch.cpp | Killed in call, after response, inside receipt transaction; request shown as uncertain, no automatic resend | AC01 |
| test_crash_after_candidate (R) | tests/fault_injection.cmake:41 | tests/fault/test_crash_after_candidate.cpp | Killed right after the candidate's durable write, before view refresh; candidate found once on reopen | AC01 |
| test_crash_during_approval (R) | tests/fault_injection.cmake:49 | tests/fault/test_crash_during_approval.cpp | Killed before/after every statement of every approval transaction; reopen shows exactly old or new whole state | AC01 |
| test_crash_during_manual_edit (R) | tests/fault_injection.cmake:56 | tests/fault/test_crash_during_manual_edit.cpp | Killed during drag, debounce and save; reopen shows last acknowledged edit; bounded transient loss announced by the badge | AC01 |
| test_fault_corruption | tests/fault_storage.cmake:31 | tests/workspace_qt/test_fault_corruption.cpp | Damaged copies (never originals) of song files get a verdict from an independent reader: detected/recovered; originals hash-unchanged | AC01 |
| core.durable_critique_standalone | tests/workspace/CMakeLists.txt:200 | tests/core_standalone/durable_critique_check.cpp | Critique loop rounds persisted; interrupted loop resumes to the same end; candidate stored before crash found once; stale and foreign bases refused | AC01, AC02 |
| core.workspace_revision_restore_standalone | tests/workspace_alternatives.cmake:55 | tests/core_standalone/workspace_revision_restore_check.cpp | Restore appends one version with equal content hash; undo returns; refusals incl. stale and read-only | AC01, AC02 |
| test_studio_restore | tests/qt/CMakeLists.txt:190 | tests/gui/test_studio_restore.cpp | Studio restore by id/name appends exact content; earlier versions loadable after reopen | AC01 |
| test_session_view_restore (R) | tests/qt/CMakeLists.txt:190 | tests/gui/test_session_view_restore.cpp | Session view state restored on reopen (UI state, not data integrity) | AC01 (weak) |

##### Experiment journal and scripted commits (AC01)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| governance.r6_journal_atomic | tests/r6/experiments.cmake:325 | tests/r6/pipeline/resume/journal_atomic.cpp | Run killed inside each atomic write (after temp synced, before rename): target absent or complete earlier version; resume removes temp, never reads it | AC01 |
| governance.r6_journal_kill_points, _2, _3 (R), _4 | tests/r6/experiments.cmake:335 | tests/r6/pipeline/resume/journal_kill_points.cpp | 60 kill points (each kind plus seeded draws), whole process tree killed, resume reaches the reference content root; 4 shards | AC01, PROC |
| cli.r6_studio_script_kill_census | tests/cli/CMakeLists.txt:725 | tests/cli/studio/script/kill_census.cpp | `studio run --atomic` killed after each line and at seeded commit statements on real SQLite: all or nothing | AC01 |
| core.r6_studio_script_atomic | tests/core/CMakeLists.txt:785 | tests/cli/studio/script/studio_script_core_check.cpp | Failing line commits nothing; per-line mode keeps earlier versions; moved target refused as stale | AC01, AC02 |

##### Concurrency (AC02)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| test_fault_edit_race (R) | tests/fault_storage.cmake:41 | tests/workspace_qt/test_fault_edit_race.cpp | Person and assistant act at once through the single writer queue; stale approval refused, candidate rebased and re-validated; no lost edit | AC02 |
| test_workspace_lock (R) | tests/qt/CMakeLists.txt:125 | tests/workspace_qt/test_workspace_lock.cpp | Two real processes: second opener read-only, edits refused, takeover only after release; killed holder never keeps the lock | AC02, PROC |
| test_fault_consent_race (R) | tests/qt/CMakeLists.txt:38 | tests/qt/test_fault_consent_race.cpp | Consent/privacy interleavings against a loopback server: no request reaches the server without consent (provider race, F39 scope) | AC02 (provider) |

##### Disk full, write failure, backup and restore (AC03)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| core.workspace_disk_fault_standalone | tests/workspace_saving.cmake:84 | tests/core_standalone/workspace_disk_fault_check.cpp | Classification table (full, permission, locked, I/O, corrupt) without paths; failed commit never "saved", head unchanged, paid work paused, retry stores once; recovery copy outside the song folder | AC03 |
| test_workspace_disk_faults (R) | tests/workspace_saving.cmake:87 | tests/workspace_qt/test_workspace_disk_faults.cpp | Real engine faults: disk full (max page count), locked, permission denied, simulated I/O, through the studio save path | AC03 |
| test_fault_disk_access (R) | tests/fault_storage.cmake:18 | tests/workspace_qt/test_fault_disk_access.cpp | Disk full and access failure during autosave; independent read-only connection checks badge invariants I1/I2 | AC03 |
| test_studio_disk_fault (R) | tests/qt/CMakeLists.txt:190 | tests/gui/test_studio_disk_fault.cpp | Real lock: badge failed with reason and actions; recovery copy loads back; retry stores once | AC03 |
| core.workspace_restore_standalone | tests/workspace_saving.cmake:101 | tests/core_standalone/workspace_restore_check.cpp | Existing target refused before reading; schema out of range refused; unreadable backup leaves no target or staging folder | AC03, AC04 |
| test_workspace_restore (R) | tests/workspace_saving.cmake:104 | tests/workspace_qt/test_workspace_restore.cpp | Verified backup restored into new folder with equal hashes; original unchanged | AC03 |
| core.workspace_archive_standalone | tests/workspace_saving.cmake:159 | tests/core_standalone/workspace_archive_check.cpp | Container round trip; existing target refused; truncated/missing end record refused; flipped byte detected with no file left | AC03, MAL |
| test_workspace_archive (R) | tests/workspace_saving.cmake:162 | tests/workspace_qt/test_workspace_archive.cpp | Real export with WAL-only versions; entries re-hashed independently | AC03 |

##### Paths, names and portability (AC04, AC06)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| core.workspace_archive_import_standalone | tests/workspace_saving.cmake:174 | tests/core_standalone/workspace_archive_import_check.cpp | Hostile archives: traversal spellings, absolute/drive paths, backslashes, device names, trailing dots/spaces, symlinks/special files, case duplicates, bombs, truncation; no target or staging left after refusal | AC04, MAL |
| test_workspace_archive_import (R) | tests/workspace_saving.cmake:177 | tests/workspace_qt/test_workspace_archive_import.cpp | Real import equals source by independent reads; source and archive hashes unchanged | AC04 |
| test_fault_archive_portability (R) | tests/qt/CMakeLists.txt:38 | tests/qt/test_fault_archive_portability.cpp | Import in a separate process into a path with spaces and non-ASCII characters, other working dir and profile | AC04, AC06 |
| test_export | tests/qt/CMakeLists.txt:20 | tests/unit/test_export.cpp:81-83 | `safeFileName`: `../evil/..\name:*?.mid` -> `evil_name_.mid`, `CON` -> `_CON`, empty -> `untitled` | AC04 |
| core.r7_platform_seam | tests/core/CMakeLists.txt:1221 | tests/core_standalone/r7_platform_seam_check.cpp | Platform seam per host: non-ASCII environment round trip, directory symlink (skipped when the OS refuses it), process functions | AC04, AC06 |

##### Malformed input and fuzzing (MAL)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| test_midi | tests/qt/CMakeLists.txt:20 | tests/unit/test_midi.cpp:70-110 | SMF refusals: truncated (5 forms), bad header, bad VLQ, bad status, running status at start, missing EOT, SMPTE division, too_large, too_many_events | MAL |
| test_mgl_robustness | tests/qt/CMakeLists.txt:20 | tests/unit/test_mgl_robustness.cpp | Adversarial plans and seeded mutations of every MGL fixture and compiled SMF bytes: typed refusals, no escaped exception, bounded time and diagnostics | MAL |
| test_mcp_fuzz | tests/qt/CMakeLists.txt:20 | tests/unit/test_mcp_fuzz.cpp | Every MCP tool with 48 seeded argument sets plus hostile JSON lines: contract result or typed error, server keeps serving, timeout typed | MAL |
| core.r6_mgl_grammar_fuzz, _coverage, _planted | tests/core/CMakeLists.txt:565 | tests/r6/mgl/fuzz/grammar_fuzz_*.cpp | 10 mutation classes x 50, each with expected code and line range; deterministic; planted parse exception is found | MAL |
| cli.mgl_fuzz_corpus, _bad_iterations, _missing_input, _usage | tests/mgl/CMakeLists.txt:10 | tests/cli/mgl_expect.cmake | CLI fuzz verb over corpus fixtures and its usage/refusal exits | MAL |
| cli.r6_mgl_fuzz_modes | tests/cli/CMakeLists.txt:526 | tests/r6/mgl/cli/mgl_fuzz_modes.cmake | Fuzz modes of the CLI with fixits | MAL |
| core.r6_schema_fuzz | tests/r6/toolsafety/fuzz/fuzz.cmake:9 | tests/r6/toolsafety/fuzz/fuzz_check.cpp | Property-based schema fuzzing with an independent oracle | MAL |
| governance.r6_fuzz_oracle_selftest | tests/r6/toolsafety/fuzz/fuzz.cmake:11 | same | Planted validator (maxLength ignored) is caught by the oracle | MAL |
| cli.r6_toolsafety_fuzz | tests/r6/toolsafety/fuzz/fuzz.cmake:15 | same | CLI subset against a golden | MAL |
| core.engine_robustness | tests/core/CMakeLists.txt:71 | tests/core_standalone/engine_robustness_check.cpp | Measured engine limits; announced deterministic fallbacks; strict mode keeps the error | MAL |
| core.r6_smf_plausibility | tests/core/CMakeLists.txt:1145 | tests/core_standalone/r6_smf_plausibility_check.cpp | Values at each limit no warning, one beyond exactly one named warning; import keeps values | MAL |
| cli.r6_smf_plausibility_warnings | tests/cli/CMakeLists.txt:243 | tests/cli/smf_plausibility/plausibility_warnings.cmake | Same through the CLI | MAL |
| cli.r6_brief_robustness | tests/cli/CMakeLists.txt:737 | tests/r6/metamorphic/plan_path/robustness_cli.cmake | Brief perturbations through the CLI plan path | MAL |
| cli.generate_strategy_malformed | tests/r6/end_user_paths/end_user_paths.cmake:10 | tests/r6/end_user_paths/exit_codes.cmake | Malformed strategy argument gives the documented exit code | MAL |

##### Process cleanup (PROC)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| governance.job_run | tests/governance/CMakeLists.txt:664 | tests/governance/job_run_test.cmake | Killing the runner (or token wrapper) leaves no orphan: a planted writer never writes its marker | PROC |
| governance.temp_leak | tests/governance/CMakeLists.txt:733 | tests/governance/temp_leak.cmake | Representative leaking tests run in a private TEMP; count of leftovers must stay 0 | PROC |

Totals: 63 registrations mapped (counting the four kill-point shards, three grammar-fuzz and four mgl_fuzz tests
separately). By case: AC01 27, AC02 8, AC03 8, AC04 6, AC05 0, AC06 2, MAL 20, PROC 7 (a test can cover several).

Looked at and **not** mapped (musical or process-governance, not reliability): core.r6_auto_fault_locator and
governance.r6_fault_set_manifest (seeded musical faults), governance.r6_operator_skills_*, governance.r7_skills_
executables, cli.prompt_key_default/prompt_tempo_default/analyze_profile_default, governance.generated_staleness_labels,
core.r6_smf_import_*, core.smf_* export fidelity, test_smf_export_v2 (F11/F22 export contract).

#### 2. Real gaps

| # | Gap | Evidence | AC | Code owner | Test owner |
|---|---|---|---|---|---|
| G1 | `writeTextAtomic` and `writeFileAtomic` rename without flushing the file to disk (no FlushFileBuffers/fsync); only the project lock file flushes (`src/workspace_qt/project_lock.cpp:166,207`). Affects .mgproj saves, export pack, candidate export, visual output; the SQLite workspace is not affected (engine durability, test_workspace_durability) | `src/core/project.cpp:105-140`, `src/midi/smf.cpp:751` | AC01 | F08 | F40 |
| G2 | No kill-during-write test for the non-workspace atomic writers (project save, export pack, candidate export, visual, key ring); the kill tests cover the workspace and the experiment journal only | name search over tests/ found none | AC01 | F08 (fault hook in the shared writer) | F40 |
| G3 | No injected write-failure (disk full / permission) test for export writers (`src/export/package.cpp`, `production_midi.cpp`, `visual.cpp`, `src/orchestration/candidate_export.cpp`); disk-fault tests cover the workspace save path only | name search found none | AC03 | F08 | F40 |
| G4 | `safeFileName` cuts at 100 **bytes** (`s.resize(100)`), which can split a UTF-8 character; no Unicode case in `tests/unit/test_export.cpp:81-83`. Two name rules exist (`src/export/package.cpp:122-143` and `src/composer/quickstart.cpp:35`); both refuse device names, but trailing-space/long-name/Unicode handling differs | code reading | AC04 | F08 (one shared name rule) | F40 |
| G5 | Export targets are not tested against a symlink or junction output folder (import side is: archive import check); only the platform seam touches symlinks and skips when the OS refuses | code and name search | AC04 | F08 | F40 |
| G6 | SMF reader refusals without a test: `midi.too_many_tracks`, `midi.tick_overflow`, `midi.meta_too_large`, `midi.sysex_too_large` (`src/midi/smf.cpp:72,93,106,120`); no hand-made malformed SMF corpus file | test_midi covers the other codes only | MAL | F10 (bounded parsers) | F40 |
| G7 | No sanitizer option or CI job (ASan/UBSan/TSan, MSVC /fsanitize) | CMakeLists.txt, cmake/, .github/workflows | AC05 | F27 | F40 (planted fault target) |
| G8 | No data-race tool on the concurrency tests (single writer queue is tested functionally only) | as G7 | AC02 | F27 (TSan job) | F40 |
| G9 | Platform coverage of the fault suites is unknown off Windows: the crash tests use TerminateProcess, and Linux/macOS registration lists were not available to the census | F05 note, configurations not covered | AC06 | F27 (CI show-only lists) | F40 |
| G10 | The independent commit oracle `governance.workspace_fault_oracle` and `governance.r6_brief_robustness_selftest` run Python; final native closure needs C++ replacements with the same fault points | tests/qt/CMakeLists.txt:76, tests/governance/CMakeLists.txt:88 | AC01, MAL | F35 / F24 (port), not F40 | F40 reviews parity |

Gap count: **10** (G1-G9 need F08/F10/F27 code or CI work; G10 is a native-closure item for F35/F24).

#### 3. Corrections to the F40 note

- The F40 note said `safeFileName` does not refuse Windows device names. That is wrong: it prefixes them with `_`
  (`src/export/package.cpp:136-143`, tested at `tests/unit/test_export.cpp:82`). The UTF-8 byte cut (G4) stands.
- The durable-rename gap (G1) applies to the file writers, not to the SQLite workspace, which has its own durability
  checks.

### R8F41 planning note: product qualification, stabilization and integration readiness (slot-2)

Static planning only. No MG ids, no bind, no Spec Kit, no configure, builds or test runs (paid window active).
Branch `round8/plan-g1-census`, input revision `e2e2415c6`. Test names come from the F05 census.

#### 1. Scope

Plan handle R8F41 (§6) with folded aliases F42 and F45 (§6.1), §8 "Single release qualification checklist", §3.3
POP-05/POP-06, §2.2 phases 6A/6B/7 and "Integration". Entry: product slices, F24/F27/F31-F40/F46 as applicable, F43
for final readiness only. Owner/reviewer: QA, PM, research, the owner/operator.

Acceptance references (case ids preserved; many are shared executions with their own assertion):
- **R8F41-AC01** Quick inspiration (human; shared R8F23-AC01): playable MIDI and task completion observed; no hidden
  paid dependency.
- **R8F41-AC02** Scoped work (human; shared R8F23-AC02): protected events exact, choice understandable; planted
  outside edit fails.
- **R8F41-AC03** Arrangement (human; shared R8F17-AC01): sections/roles reviewed; repeat-only/truncation diagnosed.
- **R8F41-AC04** Inspector (human; shared R8F21-AC04): correct distinction, reversible safe change, no auto-correction.
- **R8F41-AC05** Preset (human; shared R8F19-AC04): technical validation, human evidence level and rights.
- **R8F41-AC06** Readiness: owner/volunteer tasks and failed/unavailable host cases; explicit scope, blockers, limits.
- **R8F42-AC01..06** Exact candidate gate; no docs/Python on a disposable candidate; independent science review;
  critical mutation map; product MIDI/lock/host (shared R8F22-AC06); performance (shared R8F28-AC06).
- **R8F45-AC01..06** Branch drift (shared R8F04-AC01); spec lineage (shared R8F02-AC04); gate evidence same
  candidate (shared R8F42-AC01); honest release scope (shared R8F22-AC06); owner authorization blocks a merge;
  research handoff of the $400 protocol only.

Exit (§6): the §8 exact-candidate checklist, all predecessor evidence, explicit unsupported scopes and missing
human/host results, no automatic merge; reopen affected stabilization after any source change.

#### 2. Current facts (file:line at e2e2415c6)

- **Several release gates exist today, overlapping.** `tools/repo_check/checks/release_readiness.cpp` (1454 lines;
  rules RR1-RR4 at :12-13; fake pass RR2 :359-390; real-validation RR3 :408-436; tag/MG-135 RR4 :704-709; decision
  always HOLD per OD-4, :6), `quality_gate.cpp` (1184, "quality release gate"), `distribution.cpp` (1088, MG-299
  claims/notices/SBOM), `check_package.cpp` (414), `release_docs.cpp` (633), `owner_walkthrough.cpp` (379),
  `cmake/release_regression.cmake` (405, MG-297 offline release regression: configure, builds, tests, package,
  offline smoke), `cmake/QualityGate.cmake` (129). Reports in `docs/lab/engineering/release/` (release-readiness,
  quality-gate, final-reconciliation, offline-regression, packaging). §8 asks for **one checklist, no duplicate
  release gates**.
- **The current readiness areas are MG-range areas** (`docs/lab/engineering/release/release-readiness.md:21-31`:
  workspace MG-317..356, provider safety, performance, accessibility, fault suites, journeys, documentation, CI,
  licensing, Round 4, Round 5), not the §8 areas (authority, offline first song, scoped safety, arrangement,
  inspector/presets, MIDI/DAW, musician tasks, starter MIDI, native/kit, independent science, tests/build,
  speed/readability, security/reliability, documentation, integration). Owner-pending human items are already kept
  apart and never counted as passed (`:48-58`). That separation is the pattern to keep.
- **RR4 vs the owner's tag decision.** RR4 refuses any git tag (`release_readiness.cpp:704`). The owner approved a
  v0.1.0-rc.1 pre-release tag on 2026-12-08 (memory note "owner release decisions"); no tag exists locally today.
  F41 must turn RR4 into "tag only with a recorded owner authorization", not keep a blanket refusal.
- **Existing qualification tests to reuse:** release.offline_pre_acceptance, release.offline_smoke,
  ux.studio2_first_song, test_composer_journey, cli.r6_journeys, core.round5_journeys, governance.keyboard_journey,
  governance.owner_walkthrough, governance.sbom, governance.qt_attribution, governance.distribution,
  governance.release_readiness(+negative), governance.quality_gate(+negative), governance.r6_release_{complete,reuse,
  verify}, evidence.r7_release, docs.r6_operator_desktop_walkthrough.
- **DAW:** REAPER 7.86 qualified only for SMF export v2; Ableton 12.4.16 automated attempt incomplete
  (`docs/lab/reference/guides/daw-compatibility.md:13,16`). Owner launchers in `cmake/owner/`.
- **Gate:** `cmake/gate.cmake` default steps configure/build/test Release and core Release; reruns once and records
  known-flaky (CLAUDE.md). §8 forbids a retry-only pass as complete.

#### 3. Proposed design

1. **One checklist, data first.** A typed checklist file (`tools/release/checklist.tsv` or JSON, machine resource, not
   Markdown) with one row per §8 area: required evidence kinds (gate manifest, CTest names, human task record, host
   report), blocking rule, and status vocabulary: `technical_pass`, `human_observed`, `not_run`, `unavailable`,
   `blocker`. One reader: `release-readiness` is rewritten to evaluate this checklist on an exact candidate SHA,
   keeping RR2/RR3 logic (fake pass, mock labelled real) as rules. `quality-gate`, `distribution`, `release-docs` and
   `check-package` become evidence providers that the checklist names, not separate verdicts. Retiring any duplicate
   rule goes through F03 (classification) with a before/after assertion map; F41 never deletes a check itself.
2. **Exact candidate binding (R8F42-AC01, R8F45-AC03).** Every evidence row carries the candidate SHA and a digest;
   any row from another SHA or a dirty tree is `stale`, never pass. A retry-only pass is reported as
   `passed_on_rerun` and blocks "complete".
3. **Docs/Python-absent candidate (R8F42-AC02).** A disposable clone with `docs/` removed and no Python on PATH runs
   configure/build/required tests; uses F05's read trace if available. Planted docs read must fail.
4. **Preliminary qualification (AC01-AC05, phase 6A).** Pop slice first (OD-R8-11): owner tasks POP-05/POP-06 in a
   task record template (time, help, kept material, frustration, next change), REAPER automation on SMF export v3,
   Ableton manual import/edit/export/reimport on Windows if the owner runs it. Missing = `unavailable`, never pass.
   Starter MIDI: rights-reviewed examples with version/seed/import steps, separate from all-attempt evidence.
5. **Optional Open in REAPER (6B):** only after preliminary qualification and owner approval; separate item.
6. **Final readiness (phase 7, after F43):** final diff and ancestry (shared with F01 drift check), full gate on the
   exact candidate, three CIs, signoffs (PM, research, QA), owner merge decision recorded; the tool refuses
   "ready to merge" without it (R8F45-AC05). Any source change after stabilization reopens the affected rows.
7. **Research handoff (R8F45-AC06):** protocol readiness only; no calls, no outcomes.

#### 4. File ownership

F41 owns: `tools/repo_check/checks/release_readiness.cpp`, the new checklist data file, `tests/governance/r8/
release_*` fixtures, the task record template (data), and its specs/ folder. Reads/consumes (no edits): quality_gate,
distribution, release_docs, check_package checks (their retirement is F03), `cmake/gate.cmake` and CI (F27),
DAW launchers and comparers (F22), human-task content of F17/F19/F21/F23, F05 trace, F01 drift/ancestry check.
`docs/lab/engineering/release/*` reports are regenerated by the tool, and their final pruning is F43.

#### 5. Predecessors

All product slices (F11/F13/F14-F20/F22/F23), F24, F27, F31-F40, F46 as applicable; F01 integration checks; F03
for any gate retirement; F43 before final readiness. Preliminary qualification can start once the pop slice and F22
REAPER v3 qualification exist. X06 and the owner's merge decision for integration.

#### 6. Independent oracle and tests

- Planted evidence sets: stale SHA, dirty tree, rerun-only pass, mock labelled real, human task missing, unavailable
  host, tag without authorization; each must give the expected status (hand-written expected table, reviewer not
  the author).
- Human evidence is the owner's own record; the tool only checks presence, SHA and scope wording, never infers
  preference.
- Independent science row consumes research's sign-off; engineering cannot mark it.

#### 7. Risks

- Consolidating four gates could hide a protected rule: keep every current rule mapped (F03 map) before removal.
- Human sessions are scarce: one manageable blind session per candidate (§10.1); record "not evaluated" otherwise.
- RR4 change touches release authority: owner wording needed; default stays HOLD.

#### 8. Open questions (recommended default)

1. Checklist format: TSV or JSON? Default JSON with a fixed schema (needs nested evidence lists), read by
   mg_core's JSON reader.
2. Does release-readiness keep the old MG-range areas? Default: no; old report stays in Git history, new report
   lists §8 areas only.
3. RR4: default "tag allowed only with a recorded owner authorization id"; decision stays HOLD without it.

#### 9. Proposed grouping

- **F41-A checklist engine:** typed checklist, release-readiness rewrite, exact-candidate binding, stale/rerun rules,
  RR4 authorization rule (R8F42-AC01, R8F45-AC03/05).
- **F41-B disposable candidate checks:** docs/Python-absent build and planted read (R8F42-AC02), mutation map and
  performance rows consuming F24/F27 (R8F42-AC04/06).
- **F41-C preliminary qualification (6A):** pop tasks, REAPER v3/Ableton records, starter MIDI rights review
  (R8F41-AC01..06, R8F42-AC05, R8F45-AC04).
- **F41-D final readiness (7):** after F43; drift/lineage reuse, signoffs, owner decision, research protocol handoff
  (R8F45-AC01/02/06, R8F42-AC03).

#### 10. Cross-note grouping (F20, F40, F41)

These three are in different phases and should not share one build slot early:
- F20-A/B join the G3 product lane after F14/F19 (studio/orchestration files).
- F40-A/B/C are phase 6; F40-A's fault map can be drafted early from the census as a doc-only task.
- F41-A can start once F03's check classification exists (tooling lane, repo_check files disjoint from F05's
  test_census files); F41-C/D wait for the product slices and F43.

### R8F43 Final documentation content and count/link acceptance: planning note (static, no ids yet)

Lead brief 2026-12-09. Plan handle: round8-master-plan.md §R8F43, line 612 (phase 7; entry F41 engineering
stabilization, 02, 03; documentation and independent editorial QA). The content list is at line 1159. Its count and
link checker is R8F44 (AC01-AC06, lines 983-988). Owner direction 2026-12-09: fewer than 40 docs in total, deleted
rather than archived.

#### Scope and acceptance references

- Plain Markdown only, roughly 12-14 files, at most 39 across the union of the docs tree and ordinary prose anywhere.
  No archive and no Sphinx. No active specs on the merge candidate. Only real tool config is exempt.
- Exit: the exact list is counted; a planted 40th file and disguised prose both fail; source references and commands
  are verified; no doc is read by a native path; RC1 material stays internal; F41 readiness is final.
- AC01 First song: README and the user guide give an offline MIDI/export task that works; a stale command is caught.
- AC02 Composer: recipe and scope examples reproduce real MIDI; an unverified quality label is rejected.
- AC03 Reference: CLI, MGL and MCP examples are checked against the real executable or schema; an invented command
  fails.
- AC04 Engineering: a contributor follows the build/test instructions; docs are not machine input; a stale path or
  flag is caught.
- AC05 Research: the paper and outline stay internal; the new paper's rationale is separate; nothing is published
  without authorization.
- AC06 Consolidation: old navigation and steering duplicates are mapped and then pruned, leaving single canonical
  instructions and history references. Missing critical content blocks the prune.
- F44 checks: AC01 39 passes and 40 fails, with no docs-tree vs root loophole; AC02 prose moved into a data folder
  still counts; AC03 only approved tool config is exempt; AC04 links; AC05 spec absence; AC06 native independence.

#### Today's count (tracked files on this branch, cut from main e0315191c; out/ is untracked and out/r6-holdout was never walked)

| Where | Markdown files | Notes |
|---|---|---|
| specs/ | 9,959 | Spec Kit folders of every MG/RP feature; F43 requires none active on the merge candidate |
| docs/lab/ | 936 | engineering 602 (round3 296, round6 174, round7 54, round4 21, round5 9, archive 6, others), paper 123, reference 65 (mostly generated catalogs), eng-support 28, research-review-audit 22, design 19, prompt-kit 9, process 9, agents 9, round6 8, round7 8, cycles 8, 12 root notes, small folders |
| docs/ outside lab | 18 | README, architecture/README, cli/README + provider-state, guides (7), licenses/THIRD_PARTY_NOTICES, mcp (2), mgl (3), samples/README |
| repository root | 3 | README.md, CONTRIBUTING.md, CLAUDE.md |
| tests/ | 137 | mostly fixtures and planted inputs (fixtures/r6 28, evidence/freeze 14, evidence/runner 11, governance/r7 8, ...), a few READMEs |
| .claude/skills | 21 | Spec Kit skills (11) and the R6 experiment skills (10) |
| .specify | 6 | constitution and Spec Kit templates |
| scripts/, examples/ | 3 | README files |
| **Total** | **11,083** | 1,124 outside specs/ |

Other prose under docs/lab: 1,831 non-Markdown tracked files (JSON, CSV, MGL, MIDI, SVG and so on), plus two .txt
records in round6 (bin-root-release-manifest.txt, qt-listing.txt). docs/lab/pdf has no tracked files.

#### Dependencies that block a plain delete

1. **Registration paths** (tools/ledger/repath.cpp:21-28 kRegistrationFixed and :32-33 kRegistrationWords; never edit
   them, even path-only):
   - docs/lab/round6/experiments-r6.md, whose E-entries are hashed in scripts/experiments/frozen.json `entries`;
   - docs/lab/engineering/rounds/round6/claim-table-rules.md (sha256 in frozen.json `claim_table_rules`);
   - docs/lab/paper/v2/deviation-log.md and docs/lab/paper/deviations.md;
   - scripts/experiments/frozen.json and multiplicity_registry.json;
   - every tracked `*frozen.json` and the paths it names: docs/lab/engineering/rounds/round6/contracts/
     order-profiles.frozen.json -> order-profiles.md, seam-metrics.frozen.json -> seam-metrics.md, plus the test
     fixtures' frozen.json files.

   These stay byte-identical and in place until the X06 closeout. Deleting them afterwards needs the owner's decision,
   because the runs of record and the MG-769 freeze cite them. History is kept by commit SHA.
2. **Recorded evidence**:
   - every ledger feature's `spec_path` points into specs/;
   - `.autonomy/evidence/**` logs and the MG-867/869 retired-checks tables point at specs/ and docs/lab paths;
   - the MG-769 freeze manifest docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt (commit cddd8b152)
     is compared before each run window;
   - `mg_ledger evidence` and `owner-review --write` write docs/lab/engineering/reports/feature-evidence.md and
     docs/lab/engineering/rounds/round2/owner-review.md, and governance.owner_review fails when they are stale
     (tools/ledger/generated.cpp, premerge.cpp, reports_cli.cpp).

   Deleting specs/ and these reports needs F02 (reader/provenance seam), the F03 retirement of the checks that read
   them, and the owner's decision on the ledger after X06.
3. **Native reads of docs** (F44-AC06 "no docs read by native paths"):
   - 179 existing .md files and 151 data paths under docs/ are named in src/, tools/, tests/, cmake/ or scripts/
     (string grep, fixtures excluded). Most come from the F03 replace/retire doc checks; those disappear with F03.
   - Product build inputs under docs/: src/CMakeLists.txt:52 (round3/design/tokens.json), :70 (round3/design/icons/
     *.svg) and :106 (round4/ux/ia-catalogue.json).
   - Machine data: docs/cli/schema/*.json, docs/mgl/grammar/*, docs/mgl/mgl-1.schema.json, docs/metrics/*.json,
     docs/mcp/tool-registry.schema.json, docs/licenses/dependencies.json, docs/architecture/dependency-rules.json,
     docs/catalog/fixtures.json and docs/samples/*.
   - Generated catalogs read back by tests: docs/lab/reference/cli/command-catalog.md, parity-map.json and
     parity-report.md (src/cli/studio_catalog.cpp, cmake/regen_generated.cmake).

   All of these move to a resources path (for example `resources/`) under F02/F07 before F43, or become build
   outputs. The src/ comments that cite doc paths (src/mcp/main.cpp:3, :127; src/cli/studio_provider.cpp:1;
   src/mgl/directives.cpp:91) need their text updated, not a seam.
4. **Install**: cmake/MidiGenesisInstall.cmake installs README.md and docs/licenses/THIRD_PARTY_NOTICES.md (and the
   licence texts). Both stay.

#### Proposed final set (14 counted files plus approved config)

| # | File | Content (line 1159) | Merged from (then deleted) |
|---|---|---|---|
| 1 | README.md | first song, install, offline default, links | README.md, docs/README.md, examples/README.md |
| 2 | CONTRIBUTING.md | contributor entry, pointer to the handbook | CONTRIBUTING.md |
| 3 | docs/user-guide.md | Compose, Listen, Explore, Shape, Export; offline and AI consent; real DAW steps; troubleshooting | docs/guides/quickstart, professional, troubleshooting, ai-composer, privacy-security (user part); docs/cli/provider-state.md (user part); docs/lab/eng-support DAW notes |
| 4 | docs/composer-guide.md | recipes, theory, engines, song/album strategy | docs/guides/engines.md; docs/lab/engine-cookbook, production-strategy, songwriter-guide, ai-songwriting-agenda; prompt-kit (user part) |
| 5 | docs/reference.md | MGL, CLI, MCP and file formats (prose only; schemas move to resources) | docs/mgl/README, grammar.md, grammar/versioning.md; docs/cli/README; docs/mcp/README, tool-catalog.md (generated part becomes a build output); docs/lab/reference/** prose |
| 6 | docs/engineering.md | architecture, build, test, platforms, experiment kit, release and packaging, security and threat model | docs/architecture/README; docs/guides/build.md; docs/lab/engineering/security/*, release/*, reports/performance.md; scripts/README, scripts/experiments/README; docs/lab/pipeline-map.md |
| 7 | docs/governance.md | the one canonical process: roles, ledger, gates, slots, owner decisions in force | CLAUDE.md process sections (owner), docs/lab/process/*, docs/lab/agents/*, steer.md, round plans' standing rules |
| 8 | docs/history.md | per-round summaries with commit SHAs and ledger id ranges, replacing every round folder | docs/lab/engineering/rounds/** (round2-8 plans, archive), cycles, final reports |
| 9 | docs/research/assertion-outline.md | the owner's claims/reasons/evidence outline | docs/lab/paper outline files |
| 10 | docs/research/paper.md | internal manuscript (RC1 exploratory, internal only) | docs/lab/paper/** (v2 text) |
| 11 | docs/research/study-protocol.md | the new peer-reviewed study on the 400 USD budget | docs/lab/research-review-audit/rev14 draft, round7/baseline-readiness-note |
| 12 | docs/research/evidence-register.md | sources, claims and limitations (the source register and research register in one) | docs/lab/engineering/research/*, literature notes, docs/lab/research-review.md |
| 13 | docs/licenses/THIRD_PARTY_NOTICES.md | legal notices (installed) | unchanged |
| 14 | docs/samples.md | the shipped sample songs and how to open them | docs/samples/README.md |

Approved config, not counted (F44-AC03, owner to confirm): .specify/** (constitution and templates), the Spec Kit
skills in .claude/skills/speckit-*, and CLAUDE.md if the owner treats it as agent config. Recommended default: count
CLAUDE.md, because it carries prose rules; that brings the total to 15. The R6 experiment skills (.claude/skills/r6-*)
become kit skills under F46 or are deleted after X06.

Not counted, but must be data (F44-AC02): test fixtures and planted inputs under tests/ that a test reads. Each needs
a reader named in the per-area list. Test READMEs (album_export, script/census, r6_archive and others) merge into
docs/engineering.md and are deleted.

#### Keep, merge or delete map (by area)

| Area | Files | Action |
|---|---|---|
| specs/ | 9,959 | delete on the merge candidate after X06 (AC05 spec absence); ledger spec_path and evidence point to commit SHAs (F02); owner decision because CLAUDE.md says "Preserve historical specs/evidence" |
| docs/lab/engineering/rounds/round3..5, archive | 332 | delete; one history.md section per round |
| docs/lab/engineering/rounds/round6 | 174 | keep registration files byte-identical until X06 (see above); merge the standing rules into governance.md; delete the rest after X06 |
| docs/lab/engineering/rounds/round7, round8 | 58 | merge the durable parts (platform rules, equivalence method) into engineering.md; delete after Round 8 is absorbed (the plan prunes itself, line 612) |
| docs/lab/engineering/security, release, research, reports | about 15 | merge into engineering.md and evidence-register.md; generated reports go away with the ledger decision |
| docs/lab/paper | 123 | registration files stay until X06; manuscript and outline merge into research/*.md (internal); the rest is deleted |
| docs/lab/reference | 65 | generated catalogs become build outputs or resources; prose merges into reference.md |
| docs/lab/eng-support, design, prompt-kit, process, agents, cycles, round6, round7, research-review-audit, root notes, small folders | about 150 | merge the useful content into the 14 (AC06 map first), then delete |
| docs/ outside lab | 18 | merge into user-guide, reference, engineering and samples; keep THIRD_PARTY_NOTICES |
| tests/ Markdown | 137 | fixtures stay as data with a named reader; READMEs merge and are deleted |
| .claude, .specify | 27 | approved config (owner to confirm the list) |

#### File ownership (proposed)

The 14 final files; deletions under docs/ and docs/lab/ (except the registration files until the owner's go);
test READMEs. Not owned: tools/ledger/repath.cpp and its registration list (never edited), resources moves (F02/F07),
the governance checks (F03), and the count/link checker (F44).

#### Predecessors

F41 engineering stabilization (docs written last, on the qualified candidate); F02 (reader/provenance seam, spec
absence); F03 (doc checks retired or replaced first, otherwise deleting docs breaks CTest); F07 (resources out of
docs/); F44 (count, link and native-independence checks); X06 closeout and the owner's decisions on the registration
files, specs/ and the ledger.

#### Independent oracle and test plan

- F44 count: the exact list of 14 (or 15) passes; a planted 40th fails; a guide renamed into a data folder still
  counts; a disguised prose file in .claude fails.
- Commands and examples: every command block in the README and guides runs against the candidate binaries
  (offline). An invented command and a stale flag both fail (AC01, AC03, AC04).
- Links: local anchors and cited commit SHAs resolve with no network fetch (F44-AC04).
- Native independence: a build and test trace on the candidate shows no read under docs/; a planted docs read fails
  (F44-AC06).
- Editorial QA: the AC06 map lists each deleted file, where its useful content went, or "dropped" with a reason.
  Critical content without a destination blocks the delete.

#### Risks

- Deleting specs/ conflicts with CLAUDE.md "Preserve historical specs/evidence" and with ledger spec_path. It needs
  an owner amendment and F02 first.
- The registration and freeze files may not move or change until the owner releases them after X06; a premature
  delete breaks frozen-spec checks and the MG-769 record.
- About 70 mg_repo_check checks read docs. Deleting docs before F03 turns the gate red.
- Generated catalogs (command-catalog.md, tool-catalog.md, parity report) are both docs and test inputs. Split them
  into a build output plus a short prose section first.
- A 14-file set leaves little room for research. The paper may need more than one file; the cap of 39 allows it.

#### Open questions (recommended default)

1. Is CLAUDE.md counted? Default: yes (prose rules), and the process content moves into docs/governance.md so
   CLAUDE.md shrinks to pointers.
2. specs/ after X06: delete, with history by commit SHA? Default: yes, after F02 and an owner amendment of the
   "preserve historical specs" rule.
3. Registration files after X06: delete, or keep byte-identical as data outside the count? Default: keep until the
   400 USD study supersedes RC1, then delete on the owner's go.
4. The R6 experiment skills: default to rewriting them as F46 kit skills; delete the R6 versions after X06.
