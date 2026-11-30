# Feature Specification: MG-297 Offline release regression

**Feature Branch**: `worktree-agent-a7c66f2a9f3c2a8f9` (spec directory `297-mg-297-offline-release-regression`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-297 Offline release regression: Run complete native Debug/Release/Qt-free build, CTest, package and offline no-network verification. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Raw logs and clean regression, all new evidence mapped. Use existing MidiGenesis code and preserve historical gates. Lead constraints: re-runnable script under scripts/ that (1) configures/builds Debug+Release, runs Release ctest and the Qt-free core build+ctest (Debug ctest skipped by owner decision; Debug built only), (2) builds the CPack package into a temp dir, (3) runs packaged CLI, MCP and studio smoke (studio offscreen) with network blocked and proves zero outbound connections via per-process TCP/UDP table polling (GetExtendedTcpTable, no admin), (4) writes a manifest mapping every round-2 feature ID MG-137..MG-301 to its evidence, flagging unmapped IDs. Fast CTests for the mapping checker and no-network probe in default CTest; full run opt-in only."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker: everything runs locally
without credentials, spend or network.

- Q: What counts as evidence for a feature ID? → A: Any of: a ledger evidence path or check log that exists on disk (hash verified when recorded), or a non-empty `.autonomy/evidence/<ID>/` directory. The spec directory is listed but alone does not count as evidence.
- Q: When does the mapping check fail? → A: Default mode: only when a passed feature has no evidence, a recorded log is missing or a recorded hash differs. Release mode (final run after all merges): additionally when any ID is unmapped or not passed.
- Q: Where do run outputs go? → A: `.autonomy/evidence/MG-297/<run-id>/` by default (overridable); the package is built and extracted in a fresh temporary directory removed at the end unless keeping is requested.
- Q: How fast must the observer sample, and is a sampling miss acceptable? → A: Every 5 ms (default). Sampling only covers the program's lifetime (its sockets close when it exits), so the proxy sink and environment stripping complement it; the limit (a connection opened and closed between two samples outside the proxy path) is documented, not hidden.
- Q: Which display mode does the studio smoke use? → A: The offscreen display plugin; when the package lacks it, the build tree's offscreen plugin path is supplied and the origin recorded; the studio and its other libraries still come from the package.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One command runs the whole offline release regression (Priority: P1)

The lead, once every round-2 feature is merged, runs one command on clean main. It configures and builds both
configurations of the full application, runs the Release test suite, builds and tests the Qt-free core, builds
the distributable package in a throw-away directory, and exercises the packaged programs offline. Every step
leaves its raw, unedited log and a hash in one run manifest together with the source revision, and the run ends
with one verdict.

**Why this priority**: The acceptance is "raw logs and clean regression"; without the single run there is no
release regression at all.

**Independent Test**: run the command once; the run directory contains one raw log per step, a manifest listing
each step's command, exit code, log hash and duration, and the verdict "clean" only when every step exited 0.

**Acceptance Scenarios**:

1. **Given** a buildable tree, **When** the regression runs, **Then** the steps configure, Debug build, Release
   build, Release tests, Qt-free configure, Qt-free build, Qt-free tests, package build, package check, offline
   smoke and evidence mapping each produce a raw log and a manifest record.
2. **Given** any step fails, **When** the run ends, **Then** the verdict is "failed", the failing step and its log
   are named, later dependent steps are recorded as skipped (never as passed) and the exit code is non-zero.
3. **Given** the Debug test suite, **When** the regression runs, **Then** Debug is built but not tested, and the
   manifest states this as an owner decision rather than silently omitting it.

---

### User Story 2 - Proof that the shipped programs make no network connection (Priority: P1)

The lead needs evidence, not assertion, that the packaged command-line tool, the MCP server and the studio
(started without a display) open zero outbound connections in the default offline configuration. Each program
runs with network use blocked; an observer watches every connection and socket the program and its child
processes own while they run and records every non-loopback endpoint as a violation.

**Why this priority**: Offline default is a hard project rule; the release claim depends on it.

**Independent Test**: the observer's self-test proves it detects a connection made by a child process (a
loopback connection counted as a violation when loopback is disallowed), counts proxy attempts, and reports
zero for a quiet process, without any traffic leaving the machine.

**Acceptance Scenarios**:

1. **Given** the packaged programs, **When** the offline smoke runs, **Then** each command's exit code, observed
   endpoints, sample count and violation count are recorded, and the smoke passes only when every command exited
   as expected with zero violations and zero proxy attempts.
2. **Given** a program that connects to a non-loopback address, **When** observed, **Then** the endpoint is
   recorded as a violation and the smoke fails.
3. **Given** the observer cannot read the connection tables, **When** the smoke runs, **Then** it fails with a
   clear reason (never a silent pass).

---

### User Story 3 - Every round-2 feature mapped to its evidence (Priority: P2)

The lead and the owner need a manifest that maps each of MG-137..MG-301 to the evidence that exists for it in the
repository (gate manifests and logs recorded in the execution ledger, the feature's evidence directory, its
specification directory), flags every ID that has none, and flags any passed feature whose recorded evidence is
missing or whose recorded log hash does not match.

**Why this priority**: "All new evidence mapped" is half of the acceptance; it can be checked cheaply on every run.

**Independent Test**: run the mapping check on synthetic ledgers: a complete one maps cleanly; a passed feature
with a missing log, a mismatched hash or no evidence is flagged; a pending feature with no evidence is listed as
unmapped.

**Acceptance Scenarios**:

1. **Given** the current repository, **When** the mapping check runs, **Then** all 165 IDs appear exactly once
   with their state and evidence paths, and unmapped IDs are listed.
2. **Given** the release mode, **When** any ID is unmapped or any passed feature's evidence is broken, **Then**
   the check fails.
3. **Given** the default (in-progress) mode, **When** only not-yet-passed features are unmapped, **Then** the
   check passes and still lists them.

### Edge Cases

- A tool needed by a step is missing (CMake, CPack, Python): the step fails with its log; no later step claims a pass.
- The package directory already exists: each run uses a fresh temporary directory and removes it afterwards
  unless asked to keep it.
- The MCP server is not part of the package: the smoke runs the built server from the Release build tree and the
  manifest records that origin.
- The package ships no offscreen display plugin: the studio smoke uses the offscreen plugin from the build tree
  only when the packaged one is absent, and records which origin was used.
- A provider key or proxy variable is set in the caller's environment: it is removed from the child environment
  (values never printed) so the default offline configuration is what is measured.
- Short-lived connections between observer samples: mitigated by sampling at a fixed high rate and by the proxy
  sink (which counts any attempt routed through the standard proxy variables); the remaining limit is documented.
- Ledger log paths shared by a batch gate (one run recorded under several IDs): mapped to each ID that records it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One re-runnable command MUST execute, in order: full configure, Debug build, Release build, Release
  tests, Qt-free configure, Qt-free build, Qt-free tests, package build into a temporary directory, package
  check, offline smoke and evidence mapping.
- **FR-002**: Each step MUST write its raw output unmodified to its own log and be recorded in a run manifest with
  command, exit code, SHA-256 of the log, duration, finish time; the manifest MUST record source revision, dirty
  flag and tool versions.
- **FR-003**: A step is passed only when its exit code is 0; after a failure, remaining steps MUST be recorded as
  skipped and the run MUST exit non-zero with verdict "failed".
- **FR-004**: Debug tests MUST NOT run; the manifest MUST state "debug tests skipped by owner decision".
- **FR-005**: The offline smoke MUST run at least: the CLI version, catalog, a generate-validate-export round
  trip in a temporary directory; a full MCP stdio session; and the studio startup smoke without a display.
- **FR-006**: During each smoke command the observer MUST sample the TCP (IPv4 and IPv6) and UDP endpoint tables
  for the process and its descendants and record every endpoint; any non-loopback remote endpoint or
  non-loopback UDP binding is a violation.
- **FR-007**: The smoke MUST block ordinary network use by pointing the standard proxy variables at a local sink
  that counts and refuses every attempt, and MUST strip provider key and proxy variables inherited from the caller.
- **FR-008**: The observer MUST require no administrator rights and no firewall changes.
- **FR-009**: The mapping check MUST list every ID MG-137..MG-301 with state, evidence paths that exist, and
  problems; flag unmapped IDs; verify recorded log hashes; fail in release mode on any unmapped ID or broken
  evidence, and in default mode only on broken evidence of passed features.
- **FR-010**: The default test suite MUST include the observer self-test, the mapping check on synthetic
  fixtures, the mapping check of the repository (default mode) and an offline smoke of the built (unpackaged)
  programs; the full regression MUST NOT run in the default suite.
- **FR-011**: The committed run of this feature MUST keep its raw logs under the feature's evidence directory.

### Key Entities

- **Run manifest**: run id, source revision, dirty flag, environment, ordered step records, verdict, notes.
- **Smoke record**: command, origin (package or build tree), exit code, samples taken, endpoints observed,
  violations, proxy attempts.
- **Evidence map**: per ID: state, evidence paths, specification directory, problems; summary counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: One command produces the complete regression with one raw log per step (11 steps) and one manifest.
- **SC-002**: The offline smoke records 0 violations and 0 proxy attempts across all smoke commands.
- **SC-003**: The observer self-test detects 100% of its seeded connections and reports 0 for the quiet control.
- **SC-004**: The evidence map lists all 165 round-2 IDs; in release mode 0 are unmapped.
- **SC-005**: The fast default tests for this feature finish in under 60 seconds.

## Assumptions

- Windows 10/11 x64 with the project's MSVC, CMake, Qt and Python toolchain, same as the existing gates.
- The package format is the existing ZIP produced by the project's packaging configuration.
- The MCP server is not shipped in the package today; testing the built server is accepted evidence and recorded
  as such.
- Mid-round runs show pending features as unmapped; only the final release-mode run must show none.

## Non-goals

- No firewall rules, drivers, packet capture or administrator elevation.
- No change to the package contents, installer, signing, tags or releases.
- No ledger updates, owner-review regeneration or CI changes by the tool itself.
- No real provider, model or network endpoint is contacted, ever.
