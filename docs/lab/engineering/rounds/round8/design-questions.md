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

The class of each test is in [planning/census/governance-classes.tsv](planning/census/governance-classes.tsv), a first assignment for QA review, not a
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
