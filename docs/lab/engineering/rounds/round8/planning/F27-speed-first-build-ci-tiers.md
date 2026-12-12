# R8F27 planning note: speed-first build graph, CI, test tiers and feedback performance

Status: static planning only (no MG ids yet, no builds, no timing runs). Branch round8/plan-f27-f06, cut from
round8/integ e2e2415c6. Source facts read at that revision unless a line says main.

## 1. Scope (from the plan handle)

Master plan §4.1-4.3 and the R8F27 handle. Acceptance references quoted from §6.2 "F27 acceptance references":

- R8F26-AC01 known leaf change, AC02 unknown resource, AC03 rename/delete, AC04 batch, AC05 full gate, AC06 extended.
- R8F27-AC01 core only (Qt off, docs/Python absent), AC02 oracle warnings, AC03 incremental, AC04 Mac runtime,
  AC05 Linux runtime, AC06 FP flags.
- R8F28-AC01 clean/warm samples, AC02 edit loop, AC03 full gate, AC04 sketch, AC05 variant/export, AC06 tradeoff.
- Added by PM/research 2026-12-09 (R8F27-AC07; the PM confirms the id at allocation): byte-reproducible MSVC Release binaries
  that do not depend on the checkout path. Reason: the MG-769 same-version rebuild (T017, `build-freeze --rebuild`)
  matched the version fields, but 7 of 8 binary sha256 differed. The contract allowed that, but it weakens custody.

Exit (plan): 100% individually reviewed dispositions before any default membership change; same-host before/after
timings; 2x representative feedback target; >=25% ordinary full-gate reduction target; 10-15 min gate is a stretch
estimate, verified or revised; critical assertions and mutations kept.

Hard limits that still hold: X06 before any live gate membership change; no relabel without the OD-R8-10/15
every-test audit; token pools (4 build, 3 test; 3/2 under gate.lock); no unsafe flags; no timing runs outside a
quiet window.

## 2. Current build graph facts

Configure and options
- Root CMakeLists.txt:65-67: three options only: MIDIGENESIS_BUILD_QT, MIDIGENESIS_BUILD_TESTS,
  MIDIGENESIS_WARNINGS_AS_ERRORS. No research-tools option.
- CMakeLists.txt:86-89: `tools/` (mg_evidence, mg_evidence_poll, mg_ledger, mg_repo_check, mg_job_run,
  mg_musicxml_xsd) is added only under MIDIGENESIS_BUILD_TESTS. So mg_evidence (the evidence/freeze tool) and
  mg_ledger (the governance tool CLAUDE.md asks for) cannot be built without the test tree.
- CMakeLists.txt:96-115: every test in tests/ and tools/ gets `MG_EVIDENCE=$<TARGET_FILE:mg_evidence>` and
  `PYTHONDONTWRITEBYTECODE=1`. This is an environment value, not a build dependency, but it ties the whole suite to
  the research tool being built.
- CMakeLists.txt:51-58: configure refuses an MSVC Release cache without /O2 and /EHsc (stack overflow lesson).

Targets (add_executable/add_library)
- src/CMakeLists.txt:38 mg_platform, :46 mg_core (Qt-free), :153 midigenesis, :162 mg_mcp, :165 midigenesis_mcp,
  :173 mg_studio_cli, :180 midigenesis_studio_core; src/cli_ws/CMakeLists.txt:5,18,23 mg_ws_cli, midigenesis_ws,
  midigenesis_ws_mcp; src/gui/CMakeLists.txt:3,16 mg_gui, midigenesis_studio; src/qt/CMakeLists.txt:4
  mg_qtsupport; src/visualhost/CMakeLists.txt:3; src/workspace_qt/CMakeLists.txt:5.
- tools/evidence/CMakeLists.txt:7 mg_evidence_lib (static, links mg_core and mg_ledger_lib at :127), :130
  mg_evidence; tools/evidence/poll/CMakeLists.txt:4; tools/ledger/CMakeLists.txt:8,41; tools/repo_check:11-19.
- Tracked .cpp counts: src 767, tools/evidence 110, tests 1,214. Tests hold 138 .py files.

Test runners
- tests/cmake/MidiGenesisTestRunners.cmake:1-37: every test program is an OBJECT library linked into one of three
  runners. Static count of mg_test_program calls: mg_core_tests 462, mg_qt_tests 34, mg_studio_tests 20.
  Effect: editing any one core test relinks mg_core_tests, and every core.* test then waits for that link.
- mg_qt_tests also hosts the paid `real_validation` program; the MG-769 freeze builds, copies and hashes
  mg_qt_tests for paid runs (main 096d21906; tests/evidence/freeze_tools/freeze_tools.cmake:131). The plan (§4.1)
  wants the paid program outside any test executable. That move waits for X06 and F39/F46.

Registration patterns
- tests/CMakeLists.txt:18-70: no add_test there; per-area files are included in a fixed order; research entries
  come in through tests/governance/CMakeLists.txt:221 (tests/r6/experiments.cmake, 1,607 lines) and
  tests/evidence/CMakeLists.txt:263 (entries/m3..m8).
- Static add_test-like call counts per folder (loops make the real number larger; the census must use
  `ctest --show-only=json-v1`): r6 238, core 188, repo_check 166, cli 160, governance 78, evidence 60, r7 35.
- Labels used (static): governance 97, research 95, evidence 39, governance;ledger_cpp 14, generated 5, real 3,
  docs 2, perf 1, windows_only 1, bench 1, core 1. Most core/cli tests carry no label; tier selection by label is
  not possible today.
- Static property counts: RUN_SERIAL 136, RESOURCE_LOCK 7, FIXTURES_SETUP 37, `Python3_EXECUTABLE` mentions 139.
  TIMEOUT values: 300 x387, 600 x244, 900 x135, 120 x98, 1800 x33, 3600 x9.
- tests/CMakeLists.txt:197-203: five ledger case-set tests reserve PROCESSORS 4 each.
- tests/CMakeLists.txt:219-222: oracles and windows_only are included after the finalize step.

Presets, gate, cache
- CMakePresets.json: windows-msvc uses the Visual Studio 18 2026 generator (binaryDir build/windows-msvc);
  windows-msvc-ninja (Ninja Multi-Config, MIDIGENESIS_SCCACHE ON) and windows-msvc-ci-ninja exist. Test presets run
  jobs 16, timeout 600; core test presets exclude `^(governance|docs)\.`; agent presets jobs 8.
- cmake/MidiGenesisCompilerCache.cmake:72-74: with the VS generator sccache is reported `unsupported-generator`
  and not used.
- cmake/gate.cmake:41-45 and cmake/host_platform.cmake:34: the gate family defaults to windows-msvc (VS), so the
  gate compiles without sccache. :52 and :561-562: Ninja family exists (C38) but is opt-in.
- cmake/gate.cmake:65: default steps configure, build-release, test-release, core-configure, core-build-release,
  core-test-release. The core tree compiles mg_core a second time in build/windows-msvc-core.
- cmake/gate.cmake:544-555: test steps add `--repeat until-pass:2` and `-j 24` (GATE_TEST_JOBS).
- cmake/build_timing.cmake:1-30 already measures configure, clean, no-op and incremental builds and ctest time, but
  accepts only PRESET windows-msvc or windows-msvc-core (:27); no Ninja, Linux or macOS presets.

Reproducibility today
- cmake/MidiGenesisCompilerFlags.cmake:28 compiles with /Brepro; :49-53 links and archives with /Brepro.
- Ledger (MG-004, .autonomy/ledger.json:573 on main): "mg_core.lib and midigenesis.exe identical across 2 clean
  Release rebuilds". That proof, and the gate's `repro` step (cmake/gate.cmake:961-1013), rebuild twice in the SAME
  directory and hash only mg_core.lib and midigenesis.exe. They never test a different checkout path.
- The freeze builds in a fresh detached worktree; T017 rebuilds in another one. Paths differ, so any path that
  reaches the binary makes the sha256 differ.
- Path-dependent inputs found by static search: Release has no /Zi or /DEBUG (no PDB path in the image, per the
  Ninja compile commands in a slot tree); generated sources under the build tree (src/CMakeLists.txt:58,86,112,
  cmake/MidiGenesisBuildProvenance.cmake:58, which keeps paths out by design); 895 source files use anonymous
  namespaces; tools/evidence/op_verbs.cpp uses typeid; Qt AUTOMOC outputs live in build trees; Q_ASSERT
  (src/gui/studio_shell.cpp:1238) is off in Release. Main suspects to confirm by a byte diff: MSVC anonymous
  namespace and lambda names derived from the source path (they show in RTTI strings), and moc/rcc output paths.
  This is a hypothesis, not a finding, until the diff localises the bytes.

## 3. CI facts (read-only `gh run list/view`, 2026-12-09)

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

## 4. Speed proposals, ranked by expected gain

Ranking is a planning judgement from the reported MG-963 gate (warm build 57 s, tests 37m37s wall at -j24,
configure 39 s, core 7 s; plan §4.3) and the CI facts above. Nothing here is a measured forecast. Every item is
measured later in a quiet window with the method given.

| # | Proposal | Expected gain | Measurement later (quiet window) |
|---|---|---|---|
| P1 | Tier A relabel: move eligible historical comparisons (r7_equiv_* parity, legacy r6 dry campaigns, runner_slim old/new) to an `extended` tier, only after the every-test audit, safety replacements and X06. | Largest: tests are ~97% of gate wall. Reported family sums: r6 ~4,640 s, r7 equiv ~3,710 s, runner slim 447 s; E15 parity alone 991 s, which sets a floor at -j24. | Same commit, same host, gate test step before/after with the same jobs; record wall, critical path (longest chain incl. RUN_SERIAL), membership diff and mapped assertions. 3 samples each. |
| P2 | Critical-path tests: split or shorten the few longest tests (E15 parity, E04 ~450 s, runner_slim serial, temp_leak 271 s, journal kill shard 3 serial) without losing cases; give the rest PROCESSORS honestly. | High for wall time: with -j24 the gate is bound by the longest serial chain, not the sum. | ctest per-test times from the gate log, plus a critical-path list computed from start/end stamps; compare before/after. |
| P3 | CI signal and throughput: (a) make macOS compile shards non-blocking (continue-on-error or leave them out of the run conclusion; core/qt already compile what is missing); (b) fix core.redaction_long_input cost on MSVC (bounded scanner, shared with F10) so no shard nears 60 min; (c) review push batching or extra paths-ignore so main gets finished runs (81/100 cancelled). | High for "three CIs green" and agent wait time; no effect on local gate. | gh run history for 2 days before/after: share of runs finished, median run wall, queue delay, shard max time. |
| P4 | Gate on Ninja + sccache (family windows-msvc-ninja) once one VS-generator batch gate has passed with it (CLAUDE.md rule); keep VS for the IDE. Also lets the core tree reuse cached objects. | Medium on cold gate worktrees; small on warm (57 s). | build_timing on a fresh dir: clean, warm, no-op for VS vs Ninja+sccache, cache hit rate from `sccache --show-stats`. |
| P5 | Static path-to-label affected-test selection for the developer loop (R8F26-AC01..05), full fallback on unknown/shared/rename/delete, no cache. | Medium to high for agents (targeted tests today are hand-picked regexes). Target 2x representative loop. | Planted leaf changes: selected vs full-run failures, selection time, loop wall. |
| P6 | Target graph split: MIDIGENESIS_BUILD_RESEARCH_TOOLS (mg_evidence and research entry programs), tools usable without the full test tree (mg_ledger), product presets without research TUs. | Medium for product and edit loops; smaller for the full gate, which still builds all. | Target count and TU count per preset from the build graph (`ninja -t targets`, `-t commands`), clean build wall per preset. |
| P7 | Runner split: break mg_core_tests (462 programs) into a few area runners so a test edit relinks a small runner. | Medium for the edit loop (relink time); none for clean builds. | Leaf test .cpp touch: rebuild+relink time and tests re-run, before/after. |
| P8 | Test tiers in presets: add test presets per tier (fast, gate, extended, release) using labels, so agents and CI run a named tier, not ad hoc regexes. | Enabler for P1/P5; low by itself. | Membership manifests per preset reconciled with the census. |
| P9 | Measurement tool: extend cmake/build_timing.cmake to Ninja, core, Linux and macOS presets, and record sccache stats and critical path. | Enabler (F06 needs it). | Self-test with planted presets; same JSON schema. |

Not proposed: lowering timeouts, more retries, unsafe compiler flags, /fp changes, dropping Debug compile checks
in CI, or any membership change before the audit.

## 5. Reproducible MSVC build design (acceptance item R8F27-AC07, id confirmed by the PM at allocation)

Scope correction (lead/PM, 2026-12-09, research finding): /Brepro is already on at the freeze commit
(cmake/MidiGenesisCompilerFlags.cmake:28, 50, 52 at 3190b5597), and the same-version rebuild still gave 7 of 8
different binaries. So this item is not "add /Brepro". It covers:
(a) build-path embedding: /pathmap or /d1trimfile, PDB paths, `__FILE__` and similar;
(b) timestamps or other varying data in resources and generated files: version resources, configure-time generated
headers, windeployqt output.
Source for the research view: research/paper docs/lab/research-review-audit/rev13-reproduction-plan.md (REV-13
§0 and §3 leg A3: rebuilt-binary differences are reported as a build finding for this item, not as a record
failure).

Facts (lead answer 2026-12-09): T017 compared mg_evidence, mg_evidence_poll, mg_qt_tests, mg_repo_check,
midigenesis, midigenesis_studio_core, midigenesis_ws and midigenesis_ws_mcp. Only mg_evidence_poll matched. The
freeze was built in .claude/worktrees/freeze-mg769 and the rebuild in another detached worktree, so the two builds
differ in absolute path. out/r6-evidence is not read (paid-window guardrail).

Acceptance (as given by the lead): two clean builds of one commit from two different folders give a byte-equal
release-folder manifest, in the format of docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt on main
(header line, then "sha256  size  path" per file, sorted by path; 46 files at the freeze: 10 exe including
mg_core_tests, mg_qt_tests, sample_extension, plus Qt, FFmpeg and runtime DLLs). Checked in CI.

Static analysis (no rebuild experiments now):
- Path embedding, Release: Release has no /Zi and no /DEBUG link flag in the compile commands, so no PDB path
  should be in the images; check this in the localisation step anyway (a CodeView record would carry the PDB path).
  `__FILE__`, `assert` and std::source_location: no use in src/tools found by grep except Q_ASSERT
  (src/gui/studio_shell.cpp:1238, off in Release); tests use `__FILE__` (tests/cli/studio/**, mg_qt_tests and
  mg_core_tests are in the manifest). MSVC anonymous-namespace and lambda names derived from the source path end up
  in RTTI strings (895 files use anonymous namespaces; tools/evidence/op_verbs.cpp uses typeid).
  mg_evidence_poll is the smallest tool (317,440 bytes) and the only match, which fits a path-derived cause in the
  others. This is still a hypothesis.
- Timestamps and generated data: /Brepro covers the PE/COFF timestamp of compiler, linker and librarian. No .rc
  or VERSIONINFO file is tracked (git ls-files), so no version resource is built today; if one is added it must
  take its values from the commit, not the clock. Configure-time generated sources: src/CMakeLists.txt:58, 86, 112
  (embedded design tokens, icons, IA catalogue) and cmake/MidiGenesisBuildProvenance.cmake:58 (compiler id,
  version, /fp, Qt flag, commit; no paths, no time). They must stay free of time and absolute paths. Qt AUTOMOC
  and rcc output: check for absolute paths. windeployqt (src/cli_ws/CMakeLists.txt:51-83; cmake/lab_bin_drop.cmake:
  148-169) copies Qt DLLs and plugins and may write files such as qt.conf; the copied DLLs should be byte-equal,
  but the file set and any generated file must be checked.

Step 1, localise (after the paid window, on a new pair of dev rebuilds of one commit; never out/r6-evidence).
Build Release twice from two fresh detached worktrees with different path lengths. For each differing file: list
differing byte ranges, map them to PE sections (`dumpbin /headers`), and search both roots' path strings (UTF-8,
UTF-16) and date-like strings in the image. Classes: (a) path strings, (b) path-derived decorated names,
(c) moc/rcc/generated content, (d) timestamps or GUIDs from a tool that ignores /Brepro, (e) windeployqt file-set
or generated-file differences.

Step 2, fix by class, smallest first:
- Path strings: `/d1trimfile:<source root>\` and `/d1trimfile:<binary root>\` (undocumented; confirm MSVC 19.51
  accepts it), or a documented path-map option if the installed toolset has one (/pathmap is to be checked, not
  assumed). Applied through mg_apply_flags only.
- PDB path: if a CodeView record appears, link with `/PDBALTPATH:%_PDB%` (file name only) or keep Release without
  /DEBUG.
- Path-derived decorated names: no known flag. Use a fixed build root for study builds (a junction or `subst`
  drive pointing at the detached worktree, binary dir under it), recorded in the build record. Agreed by the lead:
  only for the post-X06 study build, never the RC1 record.
- Generated files and resources: no clock values, no absolute paths; a configure check fails if a generated source
  contains the build root or a timestamp pattern.
- windeployqt: fixed arguments, the deployed file set listed in the manifest, any written file checked for paths.
- Linux/macOS: `-ffile-prefix-map=<root>=.`, deterministic `ar`, ZERO_AR_DATE on macOS. Windows seams stay
  byte-identical.
- No change to optimisation, /fp or warning flags; governance.r7_fp_flags and R8F27-AC06 still run.

Step 3, test (release/extended tier and one CI job, not the ordinary gate):
- `repro.path_independent`: build Release twice from two different absolute roots at the same commit with clean
  trees, write the release-folder manifest in the bin-root format for each, and pass only if the two manifests are
  byte-equal. Extend gate.cmake's `repro` action (:961-1013) with GATE_REPRO_DIR2 and the full release folder
  instead of two fixed files.
- CI: one windows-ci job (manual or nightly first, to keep push runs short; owner decides if it runs per push)
  that builds in two folders on the same runner and diffs the manifests; the job uploads both manifests and the
  first differing byte ranges when it fails.
- Negatives: a planted string `__FILE__`, a planted generated file with CMAKE_BINARY_DIR, and a planted
  configure-time timestamp each make the check fail and name the file. A one-byte source change must make the
  manifests differ (no stale comparison).
- Freeze contract: a later study freeze may record manifest equality besides version fields. The live MG-769 record,
  amendment 001 and the frozen bin-root manifest are not changed.

Risks: /d1trimfile is undocumented; the fixed root adds an operator step; Qt plugin deployment may differ by
installed Qt; disclose every file that stays different.

## 6. Test tiers (proposed)

| Tier | Members | Runs when | Proof it is honest |
|---|---|---|---|
| T0 fast | Affected tests from the static path-to-label map; plus governance/docs smoke | Agent edit loop | Planted leaf mutants caught; unknown path => full |
| T1 gate | All required native product, safety, privacy/no-send, oracle-boundary and current-invariant tests, Release full + core | Every batch gate, CI | Membership manifest equals approved list; no retry-only pass |
| T2 extended | Historical parity (r7_equiv), legacy dry campaigns, full kill-point matrix, sanitizers, full oracle parity | When affected (map) and at qualification | Each row's trigger and last proof SHA recorded; not run => reported, never counted |
| T3 release | Path-independent repro, package/install, DAW/manual, perf | Release candidates | Separate log and manifest |
| Paid | Never a CTest member | Operator only | No test can spend |

Labels: `tier_fast`, `tier_gate`, `tier_extended`, `tier_release` added only after each row's disposition. A test
with no tier label stays in T1 (fail safe). Presets select tiers by label.

## 7. File ownership (to keep groups disjoint)

F27 will touch: root CMakeLists.txt (options and tools placement), cmake/MidiGenesisCompilerFlags.cmake,
cmake/MidiGenesisCompilerCache.cmake, cmake/gate.cmake (repro and tier steps), cmake/build_timing.cmake,
cmake/perf_runner_common.cmake, cmake/host_platform.cmake, CMakePresets.json, .github/workflows/*.yml,
tests/cmake/MidiGenesisTestRunners.cmake, tests/CMakeLists.txt (tier labels block at the end), a new
tests/tiers.cmake (label map), a new path-to-label map file under cmake/, tools/CMakeLists.txt.

F27 will not touch: test bodies and fixtures (F24), census scripts and outputs (F05, slot-2), baseline samples and
their report (F06, slot-2), src/ redaction code (F10; P3b is a request to F10), the paid program move (F39/F46),
the frozen MG-769 record and amendments.

Shared with slot-2: F06 runs build_timing.cmake; F27 owns its code. F27 reads the census CSV from
round8/plan-g1-census (`git show round8/plan-g1-census:<path>`) when it appears; it is not there yet at
e2e2415c6.

## 8. Predecessors

X06 (live membership changes), F01 ids, F02 reader/provenance, F05 census (per-registration inventory from
`ctest --show-only=json-v1` on every required preset), F06 baseline, F03/F24/F31 dispositions and safety
replacements; final closure after F35. P3a, P4 (after one passing VS gate), P5, P6 design, P9 and the repro
localisation do not change membership and can start before X06 on round8 branches.

## 9. Independent oracle and test plan

- Affected selection: compare selection against a full run on planted leaf, header, resource, rename and delete
  changes; unknown => full or refusal (R8F26-AC01..03, AC05).
- Tier membership: manifest per preset; reconcile counts with the census; a removed test without disposition fails.
- Core-only: Qt off, docs and Python absent: configure, build, run the native core set (R8F27-AC01).
- Oracle warnings: independent oracle targets keep warnings-as-errors and a planted link to product fails
  (R8F27-AC02; cmake/MidiGenesisOracles.cmake, cmake/OracleIndependence.cmake).
- FP: a planted /fp:fast or -ffast-math on a product target is caught (R8F27-AC06, governance.r7_fp_flags).
- Repro: section 5.
- Timings: raw samples with host, toolchain, preset, jobs, cache state and load (R8F28-AC01); different host or
  load is excluded, not averaged.

## 10. Risks

- Speed by missing coverage: blocked by the audit rule and membership manifests.
- sccache cross-slot cache poisoning or stale hits: Ninja depfiles, cache keyed on full command line; verify with a
  planted header change.
- CI changes that hide failures (non-blocking shards): only cache-warming jobs become non-blocking; test jobs stay
  blocking.
- Undocumented MSVC flag drift: test fails loudly and the fixed-root approach still holds.

## 11. Open questions (with recommended default)

Answered by the lead 2026-12-09 (recorded here):
1. T017 binaries: the 8 tools listed in section 5; only mg_evidence_poll matched. Localise on a new pair of dev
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
