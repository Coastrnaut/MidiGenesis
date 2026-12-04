# Feature Specification: Gate workflow preset, job limits and the gate manifest in CMake

**Feature Branch**: `feat/mg-841-gate-workflow-preset`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-841 (R6-265) Gate workflow preset, job limits and the gate manifest in CMake. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: a gate is one standard CMake command and writes the same manifest as before. Acceptance scenarios: `cmake --workflow --preset gate` runs all six steps; the shadow gate's two manifests have the same keys, order, step names, exit codes and log hashes for identical logs; a resumed gate skips completed steps; `ledger.py record` (or mg_ledger record once ported) accepts the new manifest; tests named here pass. Failure that must be detectable: the new manifest is rejected by record, or a step result differs from the old runner."

## Clarifications

### Session 2026-12-04

- Q: Does the Debug build come back? → A: No: the gate keeps the owner's step list (no Debug); CI keeps its Debug compile check.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.
- Q: Does the PowerShell runner become a wrapper in this feature? → A: No (lead override 2026-12-04): run-gates.ps1 stays the gate runner until the lead switches over after a passing shadow gate; the wrapper is prepared and reported, not applied.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run a gate with one standard CMake command (Priority: P1)

The lead (or any developer or agent) runs a batch gate with `cmake --workflow --preset gate` instead of a
Windows-only PowerShell runner. The gate runs the owner's six steps in order (configure, Release build, Release
tests, core configure, core Release build, core Release tests; no Debug step, CI keeps its Debug compile check), writes one raw log per step and a gate manifest
after every step, and stops at the first failing step.

**Why this priority**: the gate is the contract behind every recorded feature; a standard CMake entry point is the
first step of the owner's portable tooling direction (no PowerShell, a later Linux build possible).

**Independent Test**: on a private temporary repository with probe steps, the workflow preset runs the requested
steps in order, records each with exit code and log hash, and stops after a failing step; with the default step
list the workflow lists exactly the six owner steps in order.

**Acceptance Scenarios**:

1. **Given** a checkout with the gate feature id set, **When** `cmake --workflow --preset gate` runs without a
   step list, **Then** the gate runs exactly the six steps configure, build-release, test-release,
   core-configure, core-build-release, core-test-release in that order (no Debug step).
2. **Given** a gate whose second step fails with exit code 7, **When** the workflow runs, **Then** the first step
   is recorded as passed, the second as exit code 7 with its log and log hash, no later step runs, the workflow
   exits non-zero and prints how to resume.
3. **Given** no gate feature id, **When** the workflow runs, **Then** it stops at configure with a message naming
   the missing feature id and writes no evidence.
4. **Given** a build-job limit set through the standard `CMAKE_BUILD_PARALLEL_LEVEL` setting, **When** a build step
   runs, **Then** the step uses that many jobs and the recorded command shows it; without the setting the gate keeps
   the previous job count.

---

### User Story 2 - The new manifest is the old manifest (Priority: P1)

The ledger, the evidence index and every agent read the gate manifest. The new runner writes a manifest with the
same keys in the same order, the same step names, exit codes, log paths and log hash meaning (SHA-256 of the raw
step log bytes) as the old runner, so `ledger.py record` accepts it unchanged.

**Why this priority**: a manifest that record rejects, or a step result that differs, breaks every later gate.

**Independent Test**: the old and the new runner run the same probe steps on the same private repository; the two
manifests are compared field by field; `ledger.py record` on a temporary ledger copy accepts the new manifest and
the recorded checks match its steps.

**Acceptance Scenarios**:

1. **Given** the old and the new runner on the same commit with the same steps, **When** both manifests are
   compared, **Then** they have the same keys in the same order (top level, environment and each step), the same
   step names, exit codes and log paths, and equal log hashes for identical logs; only times, run ids and
   environment values may differ.
2. **Given** a new manifest, **When** `ledger.py record` runs on a temporary copy of the ledger, **Then** it exits 0
   and every recorded check (name, command, exit code, log, log hash, run id, kind) equals a step of the manifest.
3. **Given** a manifest whose step log was changed after the run, **When** the log hashes are checked, **Then** the
   mismatch is reported (the comparison fails).
4. **Given** a manifest with a different key order or a missing key, **When** the comparison runs, **Then** it
   fails and names the first differing key.

---

### User Story 3 - Resume an interrupted or failed gate (Priority: P2)

A gate that failed or was interrupted is resumed with the same run id. Passed steps keep their evidence and are
skipped; missing or failed steps run again; the resumed run keeps the step list it was started with.

**Why this priority**: a full gate takes about 20 minutes; resume saves the passed steps after a fix.

**Independent Test**: on a private repository, interrupt a run after its first step and fail another run at its
second step, then resume both.

**Acceptance Scenarios**:

1. **Given** a run interrupted after its first step, **When** it is resumed by run id, **Then** the first step is
   reported as skipped (already passed) and only the remaining step runs.
2. **Given** a run that failed at its second step, **When** it is resumed without a step list, **Then** it reuses
   the recorded step list (never the default list), skips the passed step and re-runs the failed one.
3. **Given** a resume with a step list that differs from the recorded one, **When** it starts, **Then** it is
   refused with a message naming both lists.
4. **Given** a run recorded at commit A while the checkout is now at commit B, **When** it is resumed in place,
   **Then** it is refused as stale source.

---

### User Story 4 - Pinned gate worktree, repro and preflight (Priority: P2)

As with the old runner, the gate can run in a persistent detached gate worktree pinned at a commit, mirroring the
evidence into the invoking checkout, and offers the repro step (two clean Release builds, binaries compared) and the
preflight step (compiler, CMake, Git and Qt kit found) without PowerShell.

**Why this priority**: the lead's batch gates run in a gate worktree so main can move on (owner 2026-12-04).

**Independent Test**: on a private repository, pin the gate worktree at an older commit, check evidence mirrored
into the main checkout with that commit as source revision, refusal to move a worktree with tracked changes, and
refusal of an unknown commit.

**Acceptance Scenarios**:

1. **Given** a pinned commit, **When** the gate runs in worktree mode, **Then** the worktree is detached at that
   commit, the manifest names it as source revision and the gate worktree path, and the logs and manifest are
   mirrored to the same relative paths in the invoking checkout.
2. **Given** a gate worktree with tracked changes, **When** a gate asks to move it to another commit, **Then** it
   is refused ("tracked changes") and the worktree stays where it was.
3. **Given** an unknown commit, **When** the gate starts, **Then** it is refused ("is not a commit") and no worktree
   is created.
4. **Given** the repro or preflight step is requested, **When** it runs, **Then** it runs through CMake alone and
   its exit code is 0 only when the binaries are identical (repro) or every required tool is found (preflight).

### Edge Cases

- A step log that cannot be written: the step is recorded as failed, never as passed.
- An unknown step name: refused before any step runs.
- A resumed run whose directory only exists in the invoking checkout (recreated worktree): copied back first.
- Old manifests written with a byte-order mark: still read on resume.
- Run ids have one-second resolution: two runs in the same second share a folder; tests wait a second.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `cmake --workflow --preset gate` MUST run the gate; its default step list MUST be exactly configure,
  build-release, test-release, core-configure, core-build-release, core-test-release, in that order (no Debug).
- **FR-002**: Gate inputs (feature id, step list, resume run id, pinned commit, gate worktree, test regex) MUST be
  given through environment variables read by the `gate` preset, because a workflow takes no arguments
  (`MG_GATE_FEATURE` required; `MG_GATE_STEPS` default the six steps; `MG_GATE_RESUME` default a new run;
  `MG_GATE_COMMIT` default `main` in worktree mode; `MG_GATE_WORKTREE` `ON` or a path, default off;
  `MG_GATE_TEST_REGEX` default none; `CMAKE_BUILD_PARALLEL_LEVEL` default 24); a missing or malformed feature id MUST
  stop the gate before any step.
- **FR-003**: Each step MUST write its combined standard output and error, unchanged, to `<step>.log` in
  `.autonomy/evidence/<feature>/<run id>/`, and the manifest MUST be rewritten after every step.
- **FR-004**: The manifest MUST have the keys of the old runner in the same order: feature, run_id,
  source_revision, worktree_dirty, kind ("native-windows"), environment (os, machine, cmake, git, powershell, and
  cxx_compiler and qt6_dir only when the Release build cache exists), requested_steps, steps (name, command,
  exit_code, log, log_sha256, duration_s, finished_utc), and gate_worktree only in worktree mode.
- **FR-005**: log_sha256 MUST be the lowercase SHA-256 of the step log bytes; a step MUST count as passed only with
  exit code 0 and a log whose hash is recorded.
- **FR-006**: The gate MUST stop at the first failing step, exit with that step's exit code (the workflow exits
  non-zero) and print the resume command; every refusal (FR-002, FR-007, FR-008, unknown step) exits non-zero before
  any step runs; a fully passed gate exits 0.
- **FR-007**: Resume MUST skip passed steps whose logs exist, re-run missing or failed steps, reuse the recorded
  step list (older manifests: the recorded step names), refuse a different explicit step list and refuse a source
  revision different from the run's.
- **FR-008**: Worktree mode MUST pin a persistent detached worktree (default `.claude/worktrees/gate`) at the given
  commit (default `main`), refuse unknown commits and worktrees with tracked changes, re-pin a resumed run at its
  recorded commit, and mirror the run directory into the invoking checkout after every step.
- **FR-009**: Build job limits MUST come from the standard `CMAKE_BUILD_PARALLEL_LEVEL` setting (default 24 in the
  gate, as before), and the presets MUST offer an agent build and test preset limited to 8 jobs, replacing the
  `start /belownormal` command lines.
- **FR-010**: The gate MUST offer the repro step (two clean Release builds of the same tree, binaries compared by
  SHA-256) and the preflight step (C++20 compiler, CMake >= 3.25, Git and a Qt 6 kit found) through CMake alone.
- **FR-011**: The new tooling MUST use standard CMake and CTest only: no PowerShell, `cmd`, Windows API, COM or
  .NET calls, no download and no network access; the product source is unchanged, the core stays Qt-free, and no studio CLI
  exit code or diagnostic code is added (tooling only).
- **FR-012**: `ledger.py record` MUST accept the new manifest unchanged and its recorded checks MUST equal the
  manifest steps.
- **FR-013**: The PowerShell runner stays the gate runner until the lead switches over after a passing shadow gate
  (lead override 2026-12-04); the switch (wrapper) is prepared, not applied, by this feature.

### Key Entities

- **Gate run**: feature id, run id (UTC `yyyyMMddTHHmmssZ`), source revision, requested steps, step results.
- **Step result**: name, command, exit code, log path (repository-relative, forward slashes), log hash, duration,
  finish time.
- **Gate manifest**: the JSON record of a gate run read by `ledger.py record`.
- **Shadow gate**: the old and the new runner on the same commit, compared manifest to manifest.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: One command runs a full gate: the workflow lists exactly 6 steps in the owner's order (test
  `governance.r6_gate_workflow_resume`).
- **SC-002**: 0 differences in keys, key order, step names, exit codes and log paths between the old and new
  manifests of the same probe run, and equal log hashes for identical logs (tests `governance.run_gates_worktree`,
  `governance.r6_gate_workflow_manifest_equal`).
- **SC-003**: `ledger.py record` accepts 100% of new manifests in the tests, with 0 check mismatches
  (`governance.run_gates_worktree`).
- **SC-004**: A resumed gate re-runs 0 passed steps (`governance.r6_gate_workflow_resume`).
- **SC-005**: The 3 named tests pass in the Release suite; the full Release suite stays green.
- **SC-006**: The shadow-gate plan (`.autonomy/evidence/MG-841/shadow-gate.md`) gives the exact commands and the
  comparison the lead runs between scheduled gates.
- **SC-007**: The worktree scenarios (US4-1..3) pass in `governance.run_gates_worktree` for both runners; the repro
  and preflight steps (US4-4) pass and fail as specified in `governance.r6_gate_workflow_resume` on small temporary
  projects (no product build).

## Assumptions

- The lead runs the real shadow gate between scheduled batch gates; this feature never runs a full gate and never
  touches the lead's gate slot.
- The `powershell` environment key is kept for manifest compatibility; the new runner records that no PowerShell
  was used.
- Offline only, zero outbound connections, 0 USD; no provider is contacted.
