# Feature Specification: Release tools: offline probe, release readiness and the release regression runner

**Feature Branch**: `feat/mg-857-release-tools-offline-readiness`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-857 (R6-282) Release tools: offline probe, release readiness and the release
regression runner. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim
reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: unchanged
verdicts in C++ and CMake. Acceptance: every listed CTest name still exists and passes on main, each negative test still
fails on its planted defect, the parity record shows identical verdicts for all 3 ported scripts, `git ls-files` no
longer lists them or their harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass. Failure
that must be detectable: a verdict differs."

## Context

The owner asked (2026-12-04) that repository tooling be portable C++ with CMake and CTest; Python stays only for
experiments. MG-836 (R6-260) created the `mg_repo_check` program that hosts repository checks as subcommands. This
feature moves the three release tools into C++ and CMake:

| Old tool | Replacement | CTest names (unchanged) |
|---|---|---|
| offline probe (MG-297, MG-585): proves a launched program and its children open no network connection | `mg_repo_check offline-probe` (modes `selftest`, `watch`, `smoke`, `pre-acceptance`) | `governance.offline_probe_selftest`, `governance.offline_probe_negative`, `release.offline_smoke`, `release.offline_pre_acceptance` |
| release readiness gate (MG-571): one status per readiness area, release always HOLD | `mg_repo_check release-readiness` (modes `verify`, `write`, `check`, `summary`) | `governance.release_readiness`, `governance.release_readiness_negative` |
| offline release regression runner (MG-297, opt-in, no CTest) | `cmake -P cmake/release_regression.cmake` | none (opt-in tool) |

The Python harnesses of the two checks (the offline probe tests and the release readiness tests) are folded into the
C++ planted cases and a CMake driver. Tools that consumed the old release readiness module (the final reconciliation
and the ledger extension tests) obtain the same summary from the C++ subcommand. The release stays on HOLD (owner
decision OD-4): nothing here creates tags, releases, publications or downloads.

## Clarifications

### Session 2026-12-05

- Q: Does the offline probe open a connection? → A: No: it inspects binaries and configuration offline, as today. (It
  observes the operating system's connection tables of the processes it starts and runs a loopback-only proxy sink; it
  never contacts a non-loopback address.)
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The offline proof keeps its verdicts (Priority: P1)

A developer, agent or the batch gate runs the Release test suite; the offline probe tests run the C++ probe under their
old names and give the same verdicts: a seeded loopback connection is detected when loopback is denied, a quiet program
is clean, the proxy sink counts each attempt, and the launched studio with the AI offer pending opens no outbound
connection.

**Why this priority**: the offline proof is a security control of the constitution (zero outbound connections before
acceptance); losing it or weakening it is the worst outcome of the move.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(governance\.offline_probe_(selftest|negative)|release\.offline_(pre_acceptance|smoke))$"`
passes, and the parity record shows the same verdicts for old and new.

**Acceptance Scenarios**:

1. **Given** the built probe, **When** `governance.offline_probe_selftest` runs, **Then** it prints
   `offline_probe selftest: OK` after detecting the seeded loopback connection, a clean quiet control and a proxy sink
   count of 1, exit 0.
2. **Given** a child program that connects to itself over loopback, **When** the probe watches it with loopback denied,
   **Then** the record lists the loopback endpoint as a violation and the probe exits 1; **When** loopback is allowed,
   **Then** the endpoint is listed, there is no violation and the probe exits 0.
3. **Given** a child that exits 3, **When** the probe expects exit 0, **Then** the record is not ok (exit 1); **When**
   the probe expects 3, **Then** it is ok (exit 0).
4. **Given** the classification table (IPv4/IPv6 loopback, mapped addresses, external peers, listeners on wildcard
   addresses, UDP sockets), **When** the probe's planted cases run, **Then** every row gets the class of the old table
   (loopback, external, listener-external, udp-external).
5. **Given** an environment with provider keys, tokens and proxies, **When** the probe prepares a child environment,
   **Then** the matching names are removed and only their names are recorded (never values), every proxy variable
   points at the local sink and `NO_PROXY` is empty.
6. **Given** a pre-acceptance record with an external endpoint, a proxy attempt, a missing or non-refusing state line,
   a non-zero exit, no samples or a timeout, **When** the verdict is computed, **Then** it fails with the old reason
   text; a clean record or a loopback-only record passes.
7. **Given** the built studio, **When** `release.offline_pre_acceptance` runs, **Then** it prints
   `pre-acceptance: NO OUTBOUND CONNECTION` (offer pending, 0 violations, 0 proxy attempts).
8. **Given** the built CLI, MCP server and studio, **When** `release.offline_smoke` runs, **Then** every command of the
   smoke plan is clean and it prints `offline smoke: OFFLINE`.
9. **Given** a host where the connection tables cannot be read, **When** any observing mode runs, **Then** it prints
   `offline_probe: observer unavailable: ...` and exits 2 (never a clean result).

### User Story 2 - The release readiness gate keeps its verdicts and its report (Priority: P1)

The gate, the lead's helper and the batch gate run the readiness gate; it reports the same area statuses, the same
integrity errors and the same release HOLD, and `write` produces the committed report byte for byte as before.

**Why this priority**: the report is regenerated after every ledger record; a byte difference would make the
committed report flip or go stale.

**Independent Test**: `governance.release_readiness` and `governance.release_readiness_negative` pass; `write` on the
current tree leaves `docs/lab/engineering/release/release-readiness.json` and `.md` unchanged.

**Acceptance Scenarios**:

1. **Given** the current tree, **When** `governance.release_readiness` runs, **Then** it prints
   `release readiness integrity: OK` followed by `release readiness: <go|pending|no-go>; release: HOLD (OD-4)`, exit 0.
2. **Given** the current tree, **When** the `write` mode runs, **Then** the two report files are byte-identical to the
   old tool's output, and `check` then prints `release readiness report: OK`.
3. **Given** a synthetic repository where every feature passed, **When** `verify` runs, **Then** eight areas are go,
   licensing is hold, the verdict is go and the release is HOLD.
4. **Given** planted defects (an area id missing from the ledger, a pass without checks, without a native check, with
   a non-zero exit, a changed or missing log, no source revision, a real-validation pass with mock kind, mock marker,
   missing or changed evidence, a tag, a release candidate recorded as pass), **When** `verify` runs, **Then** it exits
   1 with the old `[RR1]`..`[RR4]` line for that id and the integrity OK line is absent.
5. **Given** a pending, failed or blocked member, a performance blocker, a refused newest CI verdict, no CI verdict,
   an older refused verdict, owner-pending sub-gates, wrapped owner-decision bullets and the Round 4 declaration with
   and without the amendment, **When** `verify` or `write` runs, **Then** the area statuses, findings, owner-pending
   lists and titles equal the old tool's.
6. **Given** a missing ledger, an unreadable performance manifest or a missing packaging review, **When** `verify`
   runs, **Then** it prints `release readiness: error: ...` and exits 2.
7. **Given** a written report and a changed ledger, or no report, **When** `check` runs, **Then** it prints `STALE ...`
   and exits 1.
8. **Given** the final reconciliation or the ledger extension tests, **When** they need the readiness summary,
   **Then** they get the same verdict, decision, area statuses, owner-pending count and error list from the C++
   subcommand, and report it unavailable (with the input error) when it cannot run.

### User Story 3 - The release regression runs through CMake (Priority: P2)

The owner or an agent runs the opt-in offline release regression with `cmake -P cmake/release_regression.cmake`
instead of PowerShell; the steps, their order, the per-step logs, the manifest keys and the verdict are the same.

**Why this priority**: the runner is opt-in and outside CTest; it matters for releases, which are on hold.

**Independent Test**: running the script with a failing build step writes a manifest with the same keys and step
statuses (failed step, later steps skipped, verdict failed) as the PowerShell runner under the same condition.

**Acceptance Scenarios**:

1. **Given** a step that fails, **When** the runner reaches it, **Then** the step is recorded failed with its exit code
   and log sha256, every later step is recorded skipped, the verdict is `failed` and the runner exits 1.
2. **Given** all steps pass, **When** the runner ends, **Then** the verdict is `clean` and it exits 0.
3. **Given** the package, package-check and offline-smoke steps, **When** they run, **Then** their temporary files go
   to the run's folder under the build tree (TEMP/TMP set for those steps only), removed at the end unless kept.

### Edge Cases

- A connection opened and closed between two samples outside the proxy path can be missed (the old documented limit;
  kept and stated in every report).
- A process id reused by an older unrelated process is not taken as a descendant (creation-time rule kept).
- The readiness gate on a checkout that is not a git repository reports no tags (as the old tool did when git failed).
- Text with non-ASCII characters in the ledger is written unescaped in the JSON report (old `ensure_ascii=False`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The offline probe MUST offer the modes `selftest`, `watch`, `smoke` and `pre-acceptance` with the options
  the tests and the regression runner pass (`--allow-loopback`/`--deny-loopback`, `--expect-exit`, `--timeout`,
  `--origin`, `--mcp-origin`, `--cli`, `--mcp`, `--studio`, `--qt-bin`, `--out`), the same exit codes (0 clean, 1
  violation or failed check, 2 observer unavailable or usage error) and the same verdict lines.
- **FR-002**: The probe MUST keep the observation rules: TCP (IPv4, IPv6) and UDP rows owned by the started process or
  a descendant, sampled about every 5 ms; a non-loopback remote endpoint, a non-loopback listener or a non-loopback UDP
  socket is a violation; with loopback denied every endpoint is a violation.
- **FR-003**: The probe MUST keep the blocking rules: a loopback proxy sink counts and refuses each connection; provider
  key, token, secret and proxy variables are stripped from child environments (names counted, values never read out).
- **FR-004**: The pre-acceptance verdict MUST fail on an observer error, timeout, no samples, a non-zero exit, any
  violation, any proxy attempt, a missing `online-offer:` state line or a state line without `contact=refused`.
- **FR-005**: The smoke and pre-acceptance reports MUST keep their schema names and keys
  (`midigenesis.offline-smoke`, `midigenesis.offline-pre-acceptance`).
- **FR-006**: The readiness gate MUST offer `verify`, `write` and `check` with the old outputs, exit codes and rules
  RR1..RR4, the nine Round 3 areas plus the Round 4 and Round 5 areas when the ledger declares them, and `write` MUST
  produce byte-identical report files.
- **FR-007**: The readiness gate MUST offer a machine-readable summary (verdict, decision, area statuses, owner-pending
  count, error list) for the final reconciliation and the ledger extension tests, with an alternative ledger path for
  the latter.
- **FR-008**: The release regression runner MUST run the same eleven steps in the same order, write one log per step and
  one manifest with the same keys (`schema`, `version`, `feature`, `run_id`, `source_revision`, `worktree_dirty`,
  `kind`, `environment`, `notes`, `steps`, `verdict`; per step `name`, `command`, `status`, `exit_code`, `log`,
  `log_sha256`, `duration_s`, `finished_utc`), skip every step after a failure and accept the old options (output folder,
  complete-mapping mode, keep package, jobs).
- **FR-009**: Every CTest name listed in the Context table MUST stay registered with the same pass expression; the
  `ctest -N` name list MUST be identical before and after.
- **FR-010**: The three old files and the two Python harnesses MUST be removed from the repository in the commit that
  switches their registrations, after the parity record shows equal verdicts on the current tree and on every planted
  negative case.
- **FR-011**: The parity record MUST be committed for governance.r6_repo_check_batch_parity and in
  `.autonomy/evidence/MG-857/parity.md`.
- **FR-012**: Guides and engineering docs that name the old commands MUST name the new ones; the docs check that
  requires the pre-acceptance command text MUST require the new text.
- **FR-013**: The new code MUST stay Qt-free, offline (zero outbound connections, no provider contact, 0 USD) and
  download-free; the probe touches only loopback addresses; its CMake MUST use no `cmd` or `powershell`.
- **FR-014**: Evidence and parity records MUST contain no credentials, environment values or user home paths (paths
  under the user profile are redacted to `%USERPROFILE%` before commit); exit codes stay 0/1/2 with no new codes.

### Key Entities

- **Watch record**: one observed program run (exit code, expected exit, timeout, samples, observer error, endpoints,
  violations, output tails, ok).
- **Readiness report**: verdict, areas (status, counts, pending/failed/holds, findings, owner-pending, context), release
  decision, owner decisions, integrity errors, quality statement.
- **Regression manifest**: run id, revision, dirty flag, environment, notes, steps, verdict.
- **Parity record**: per check and case, the old and new exit code, defect count and defect digest.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the parity cases (current tree plus every planted negative case of the three tools) show equal
  exit codes and defect lines for old and new.
- **SC-002**: The four named tests (`governance.offline_probe_selftest`, `release.offline_pre_acceptance`,
  `governance.release_readiness`, `governance.r6_repo_check_batch_parity`) and every other CTest name in the Context
  table pass in the Release suite; the full Release suite passes.
- **SC-003**: `ctest -N` lists exactly the same test names before and after (0 added, 0 removed).
- **SC-004**: `git ls-files` lists none of the three old tools and none of their two harnesses.
- **SC-005**: The committed readiness report is unchanged by a `write` on the current tree (0 bytes differ).

## Assumptions

- The observer necessarily reads operating-system connection and process tables; this OS-specific part is isolated in
  one platform layer of the probe (documented in the plan); on hosts without it the probe reports the observer
  unavailable (exit 2), exactly as the old tool did off Windows.
- The final reconciliation tool (retired later by MG-867) stays Python; only its readiness call changes.
- Historical handoff pages and research-owned docs under docs/lab that cite the old commands are not edited; they are
  listed in the final report.
- The regression runner is not run in full in a build slot (it builds Debug, the core presets and the package); its
  parity is shown on an early-failure run and on the manifest keys.
