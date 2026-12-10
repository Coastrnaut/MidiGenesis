# R8F40 planning note: reliability, recovery, security and portability (slot-2)

Static planning only. No MG ids, no bind, no Spec Kit, no builds or test runs. Branch `round8/plan-g1-census`, input
revision `e2e2415c6`. Test names come from the F05 census.

## 1. Scope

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

## 2. Current facts (file:line at e2e2415c6)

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

## 3. Proposed design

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

## 4. File ownership

F40 owns: new `tests/reliability/` (fault map fixtures, kill/disk-full/path/concurrency tests, malformed SMF corpus),
a sanitizer suppressions file (if any) and the F40 spec. Requests, not edits: atomic write + fsync + name rule (F08:
`src/core/project.cpp`, `src/platform/**`, `src/midi/smf.cpp` I/O), sanitizer option and CI jobs (F27: CMakeLists,
presets, workflows), parser bounds (F10), consent/no-send (F39), DAW host matrix (F22). Does not touch generators,
UI, ledger or frozen records.

## 5. Predecessors

F08 (shared write/path helpers), F09 (layout), F14 (transactional edit), F22 (DAW matrix), F24 (test taxonomy;
fault tests stay separate processes), F27 (sanitizer jobs, platform presets), F35 (native closure), F39 (no-send).
F40 is late (phase 6) by design; the fault map can be drafted earlier from the census.

## 6. Independent oracle and tests

- Fault cases use real processes and real kills (no in-process fakes for kill/restart), hash of the last accepted
  revision computed before the fault by the test, not by the product.
- Path cases: hand-written expected verdicts per name (allowed / refused + code).
- Sanitizer evidence: CI logs; a planted use-after-free in a test-only target proves the job catches errors.
- Independent QA reviewer signs the fault map (not the author).

## 7. Risks

- Sanitizers with Qt and MSVC may be noisy or unsupported: report as limits, do not suppress silently.
- fsync adds latency to autosave: measure with F06 samples before and after.
- Overlap with F08/F10/F27 files: requests only; one writer per path.

## 8. Open questions (recommended default)

1. Durable rename (fsync) for every atomic write or only workspace/project saves? Default: workspace, project and
   export pack; caches excluded.
2. Windows ASan in CI? Default: no, manual job only; Linux ASan/UBSan/TSan in CI.
3. Is a junction treated like a symlink? Default: yes, refused at import/export roots.

## 9. Proposed grouping

- **F40-A fault map and gaps:** AC01, AC02, AC03 tests + malformed SMF corpus (with F08 requests).
- **F40-B paths and names:** AC04 tests and the shared rule request (Unicode cut, links, one rule for both callers).
- **F40-C sanitizers and platform:** AC05, AC06 matrix, dependency/license rerun, beginner walkthrough.
