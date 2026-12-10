# Feature Specification: Build and generation timing tooling

**Feature Branch**: `round8/mg-1005-1010-census` (group G2; spec folder `specs/1008-mg-1008-build-timing-tooling`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1008 (Round 8, handle F27-F (F28), group G2, wave 1). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F28-AC01..AC03 (tooling, now) and R8F28-AC04..AC06
(samples, after the paid window), round8-master-plan.md section 6. Files: `cmake/build_timing.cmake`,
`cmake/perf_runner_common.cmake`, timing presets in `CMakePresets.json` (shared file S4, this feature is its first
writer). Predecessor MG-1005; successor MG-1009 (timing summary, R8F06-AC02 shared execution with R8F28-AC01).

**Timing samples: after the window.** No timing sample of the product is taken before the paid window closes (Sat
Dec 12 23:59 EST), and later samples are taken only in a quiet window. This feature ships the tooling and proves it on
a planted fixture project.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default.

- Q: Does the existing report of the build timing runner change? → A: No. Its JSON report keeps its fields (Round 6
  parity record `tests/repo_check/r6-288/expected-fields.json`); everything new goes to a separate sample manifest
  `<LABEL>.manifest.json` (schema `mg.timing_sample/1`) written beside it. The existing default step list and refusal
  texts stay as they are.
- Q: How is a warm build told apart from a clean build? → A: A new step `warm-rebuild` cleans the build outputs
  (untimed, logged) and then times a full build with the compiler cache already filled by an earlier build; the
  manifest labels each sample `configure`, `clean`, `warm`, `noop`, `edit`, `list`, `test` or `generation`. The name
  `warm-build` stays refused (an existing negative test uses it).
- Q: What makes an edit-loop sample stale? → A: The `edit` step touches `EDIT_FILE` and requires that the declared
  output `EDIT_OUTPUT` (relative to the binary folder) is newer after the build than before it. If it is not, the
  sample is `stale`, the step counts as failed and the run exits 1.
  The existing `touch-*` steps keep their behaviour (kind `edit`, `stale` null: they name no output).
- Q: How are competing builds detected? → A: Before the first step the runner probes the machine-wide token folder
  (the build-token wrapper's folder: `-DTOKEN_DIR`, else `MG_BUILD_TOKEN_DIR`, else the main checkout's
  `.claude/worktrees/build-tokens`) without waiting: gate lock held, build tokens held, test tokens held. A sample is
  `comparable` only when no gate lock and no test token is held, at most one build token is held (the runner's own),
  and the source is not dirty. A missing folder gives `competing: unknown` and `comparable: false` unless
  `-DTOKEN_DIR=NONE` declares a dedicated host (recorded as `declared`).
- Q: What identifies the host? → A: A host id: the first 16 hex digits of the SHA-256 of the host name and the logical
  processor count. The host name itself is never written.
- Q: How are generation steps timed without fixing the product commands now? → A: `generate-sketch`,
  `generate-variant` and `generate-export` each take a command (`-DSKETCH_COMMAND`, `-DVARIANT_COMMAND`,
  `-DEXPORT_COMMAND`, CMake lists) and declared outputs (`-DSKETCH_OUTPUTS` and so on); the runner times the command
  and writes each output's SHA-256 into the manifest. A missing output fails the step. The product commands are chosen
  when samples are taken (after the window).
- Q: What is the test-set map for full-gate comparisons? → A: When a `ctest-list` or `ctest` step runs, the runner also
  lists the tests with `ctest --show-only=json-v1` (no test runs) and records the count and the SHA-256 of the sorted
  test names, so two full-gate samples can be compared only when their test sets match (MG-1009 does the comparison).
- Q: How fine is the stale check's time comparison? → A: Microsecond file timestamps; when the file system gives
  equal timestamps the sample is stale (never a pass by default). The touch is made at least one second after the
  output's previous write by waiting up to one second when needed.
- Q: Can the token probe disturb another holder? → A: No: each lock is tried with a zero timeout and released at once,
  the same probe the build-token wrapper uses; a lock that is held is only counted.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Comparable clean and warm samples (Priority: P1)

R8F28-AC01 (shared execution with R8F06-AC02): an engineer times configure, clean and warm builds of one preset with
fixed jobs and gets a sample manifest that records host id, preset, configuration, jobs, compiler-cache status,
revision, dirty state, competing builds and per-step kind, seconds and exit code, so samples from different hosts or
under a competing build can be excluded.

**Why this priority**: timing claims in Round 8 compare samples; uncomparable samples must be visible.

**Independent Test**: the fixture project timed with `configure,clean-build,warm-rebuild,noop-build`; a planted held
gate lock.

**Acceptance Scenarios**:

1. **Given** the fixture project and an empty planted token folder, **When** the runner times
   `configure,clean-build,warm-rebuild,noop-build`, **Then** it exits 0, the report has its unchanged fields and the
   manifest lists four samples with kinds `configure`, `clean`, `warm`, `noop`, a 16-hex host id and
   `comparable: true`.
2. **Given** a planted token folder whose gate lock is held by another process, **When** the runner times a step,
   **Then** the manifest records `gate_lock: true` and `comparable: false` with the reason.
3. **Given** no token folder, **When** the runner times a step, **Then** competing builds are `unknown` and
   `comparable: false`.

---

### User Story 2 - Edit-loop samples with a stale check (Priority: P1)

R8F28-AC02 (shared with R8F27-AC03): an engineer times the rebuild after touching one leaf source or header; a touch
that rebuilds nothing is caught as stale instead of reported as a fast edit loop.

**Independent Test**: the fixture project with `EDIT_FILE` a dependency of `EDIT_OUTPUT` (fresh) and a non-dependency
(stale).

**Acceptance Scenarios**:

1. **Given** `EDIT_FILE=src/test.txt` and `EDIT_OUTPUT=fixture.stamp`, **When** the `edit` step runs, **Then** the
   sample is `edit`, `stale: false`, exit 0.
2. **Given** an `EDIT_FILE` the output does not depend on, **When** the `edit` step runs, **Then** the sample is
   `stale: true`, the run exits 1 and prints `stale edit sample`.

---

### User Story 3 - Full-gate test-set map and generation samples (Priority: P2)

R8F28-AC03 tooling: a full-gate sample carries the test-set count and hash so a comparison with a missing case is
refused later. R8F28-AC04/AC05 tooling: generation steps are timed with their outputs hashed so duplicate or corrupted
results can be checked; the samples themselves are taken after the window.

**Independent Test**: the fixture project's `ctest-list` step; a `generate-sketch` command that copies a planted file;
a generation command whose declared output is missing.

**Acceptance Scenarios**:

1. **Given** the `ctest-list` step, **When** it runs, **Then** the manifest's `test_set` has `count` 1 and a 64-hex
   hash.
2. **Given** `SKETCH_COMMAND` writing one output, **When** `generate-sketch` runs, **Then** the sample is
   `generation` with the output's SHA-256.
3. **Given** a declared output that the command does not write, **When** the step runs, **Then** it fails with
   `missing output` and the run exits 1.

### Edge Cases

- A generation step without its command is refused before any step (exit 2); so is `edit` without `EDIT_FILE` or
  `EDIT_OUTPUT`, or with an `EDIT_FILE` that does not exist.
- The new Ninja and timing presets use their own build folders; the runner refuses each preset's own build tree.
- Unknown presets and unknown steps stay refused with the existing texts (`unknown preset`, `unknown step`).
- Output paths in the manifest are relative to the binary folder; the host name is never written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The runner MUST keep its existing report fields, default steps and refusal texts (Round 6 parity).
- **FR-002**: The runner MUST accept the presets `windows-msvc`, `windows-msvc-core`, `windows-msvc-ninja`,
  `timing-ninja-release`, `linux-gcc`, `linux-clang` and `macos-appleclang`, and refuse each one's own build tree.
- **FR-003**: The runner MUST write `<LABEL>.manifest.json` (schema `mg.timing_sample/1`) with label, preset,
  configuration, jobs, host id, logical processors, compiler-cache status, revision, dirty flag, competing builds,
  comparable flag with reasons, test set and one sample per step (step, kind, seconds, exit code, stale, outputs).
- **FR-004**: Step `warm-rebuild` MUST clean (untimed, logged) and time a full build, kind `warm`; a failed warm-rebuild
  stops the run like a failed configure or clean build.
- **FR-005**: Step `edit` MUST touch `EDIT_FILE`, time the build and mark the sample stale when `EDIT_OUTPUT` is not
  newer after the build; a stale sample fails the run (exit 1, `stale edit sample`).
- **FR-006**: Steps `generate-sketch`, `generate-variant`, `generate-export` MUST time their command and hash every
  declared output; a missing output fails the step.
- **FR-007**: The runner MUST probe the token folder without waiting and set `comparable` per Clarifications.
- **FR-008**: `ctest-list` and `ctest` steps MUST add the test-set count and hash from `ctest --show-only=json-v1`.
- **FR-009**: `CMakePresets.json` MUST gain a configure preset `timing-ninja-release` (own folder
  `build/timing-ninja-release`, Release, inheriting the Ninja preset) and a matching build preset, and nothing else.
- **FR-010**: CTest `governance.r8_build_timing_fixture` MUST prove US1..US3 on the planted fixture project (copied
  into the build folder; never the product tree), and the existing `governance.r6_perf_runner_cmake` MUST still pass.
- **FR-011**: No product timing sample is taken by this feature; the manifest note and the runner's header say product
  samples are taken only in a quiet window (the spec notes record that this means after the paid window, Sat Dec 12
  23:59 EST; permanent files carry no date).

### Key Entities

- **SampleManifest**: schema, label, preset, configuration, jobs, host_id, logical_processors,
  compiler_cache_status, source_revision, source_dirty, competing {state, gate_lock, build_tokens, test_tokens},
  comparable, not_comparable_reasons, test_set {count, sha256}, samples[], note.
- **Sample**: step, kind, seconds, exit_code, stale (true/false/null), outputs [{path, sha256}].

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All planted fixture scenarios pass (clean/warm kinds, competing gate lock, unknown competing, fresh and
  stale edit, test-set map, generation hash, missing output, refusals).
- **SC-002**: The existing Round 6 runner test passes unchanged.
- **SC-003**: No manifest contains the host name.
- **SC-004**: Zero product timing samples are recorded before Sat Dec 12 23:59 EST.

## Assumptions

- MG-1009 summarises manifests (medians, variability, comparability); MG-1010 and the window samples use the tooling.
- The fixture project has no compiler language, so the tests take seconds and measure nothing about the product.
