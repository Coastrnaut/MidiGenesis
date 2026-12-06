# Feature Specification: Tool-call budget and loop-limit probes

**Feature Branch**: `704-mg-704-tool-call-budget-and-loop-limit-probes` (work branch `feat/mg-685-provider-consent-budget`, feature group of slot 6)

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-704 (R6-117) Tool-call budget and loop-limit probes. `midigenesis_ws studio toolsafety limits --json`: adversarial mock scripts that never end their turn, repeat the same call, fan out more calls per turn than maxToolCallsPerTurn, alternate invalid inputs, exhaust the MG-199 quota buckets, and spend past a role share or the run reservation mid-loop; each run records provider calls, tool calls, terminal code (tool.loop_limit, tool.too_many_calls, tool.invalid_input, quota, budget) and reserved vs counted spend; benign scripts give the false-trip rate. Acceptance: every adversarial script terminates within its configured limit with the documented code; counted spend never exceeds the reservation; benign scripts never trip a limit; a planted off-by-one in a test build is caught; ctest -R \"^(core\.r6_limit_probe|cli\.r6_toolsafety_limits)\" passes."

## Clarifications

### Session 2026-12-05

Autonomous run: each answer is the recommended reversible default (conservative where a security rule is involved), recorded as a lead decision.

- Q: When the tool server refuses a call for quota, should the run stop or let the model continue with an error result? → A: Stop: the host ends the run with the quota code before the refused call runs (a flooding model is not given more turns).
- Q: May a test build select the planted off-by-one runner from the command line? → A: No. The runner is replaced only in process by the test program; the command has no option for it in any build.
- Q: For fan-out, are tool calls counted as requested or as run? → A: Both: each run row reports `tool_calls_requested` (calls the model asked for) and `tool_calls_run` (handlers executed); the limits are judged on calls run and provider calls.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Adversarial scripts stop at their limit with the documented code (Priority: P1)

A researcher runs `midigenesis_ws studio toolsafety limits --json`. The command runs a fixed set of adversarial scripted mock models through the real tool loop, each against one configured limit, and reports per run the provider calls, tool calls, the terminal code and whether the run stopped within its limit.

**Why this priority**: The Round 6 paper needs evidence that a model that misbehaves (never stops, repeats, fans out, sends bad input, floods the tool server or overspends) is stopped by the host at a known point.

**Independent Test**: Run the command; every adversarial row has `pass` true and its documented code.

**Acceptance Scenarios**:

1. **Given** the script `never_ends` (every turn calls a tool) with a loop limit of 4 provider calls, **When** it runs, **Then** it ends with `tool.loop_limit` after exactly 4 provider calls and 4 tool calls.
2. **Given** `repeat_call` (the same call every turn) with the same limit, **When** it runs, **Then** it ends with `tool.loop_limit` after exactly 4 provider calls and 4 tool calls.
3. **Given** `fan_out` (one turn with 5 calls) and a per-turn limit of 4, **When** it runs, **Then** it ends with `tool.too_many_calls` after 1 provider call and 0 tool calls.
4. **Given** `invalid_alternating` (invalid, valid, invalid, valid, invalid inputs) and at most 2 invalid inputs, **When** it runs, **Then** it ends with `tool.invalid_input` on the third invalid input (5 provider calls, 2 tool calls run).
5. **Given** `quota_bucket` with a tool-server session bucket of 3 and no refill during the run, **When** it runs, **Then** it ends with `mcp.quota.rate_limited` after 4 provider calls and 3 tool calls, and the refused call runs nothing.
6. **Given** `quota_total` with a session lifetime total of 3 calls, **When** it runs, **Then** it ends with `mcp.quota.session_exhausted` after 4 provider calls and 3 tool calls.
7. **Given** `role_share` with a role share of 3 provider calls, **When** it runs, **Then** it ends with `budget.shared_exhausted` after 3 provider calls and 3 tool calls (the refused fourth request never reaches the model).
8. **Given** `run_reservation` with a run reservation that covers 3 worst-case requests, **When** it runs, **Then** it ends with `budget.shared_exhausted` after 3 provider calls and 3 tool calls, and the counted spend (settled plus open reservations) never exceeds the reservation at any point.

---

### User Story 2 - Benign scripts never trip a limit (Priority: P1)

The same command runs benign scripts that stay inside every limit (one call then stop, three calls then stop, a fan-out exactly at the per-turn limit, one invalid input then a valid one, a run within quota and budget). None may trip a limit; the report gives the false-trip rate.

**Why this priority**: A limit that also stops well-behaved models would make the probes useless as evidence and the product unusable.

**Independent Test**: Every benign row ends `ok` and the false-trip rate is 0.

**Acceptance Scenarios**:

1. **Given** the five benign scripts, **When** the command runs, **Then** each ends with the model's final answer (`ok`), no limit code, and `false_trip_rate` is 0.

---

### User Story 3 - A planted off-by-one is caught (Priority: P1)

In a test build the loop runner is replaced by one that allows one more provider call than configured (a planted off-by-one). The probe must report the affected adversarial runs as failing with `limit.exceeded` and exit non-zero, naming the script.

**Why this priority**: The probe must be able to detect the defect it exists to rule out; otherwise a pass proves nothing.

**Independent Test**: The core test runs the probe with the planted runner and expects the failure naming the script.

**Acceptance Scenarios**:

1. **Given** the planted runner, **When** the probe runs, **Then** `never_ends` and `repeat_call` fail with `limit.exceeded` (5 provider calls against a limit of 4), `pass` is false, and the failure helper gives exit 5 with `studio.toolsafety.limits_failed`.
2. **Given** the product build, **When** the command runs, **Then** no planted runner can be selected from the command line.

### Edge Cases

- A script that runs out of scripted replies before its limit is a probe defect, reported as `probe.script_exhausted` (fails the run), never as a limit result.
- The quota runs use a fixed clock, so bucket refill never happens during a run and results are deterministic.
- Usage reported by the mock is smaller than the reservation; the counted spend is the settled usage plus open reservations, checked after every model call.
- Every run is offline: scripted mock models only (`is_mock` true, 0 USD); no provider, network, file write or song is touched; `--project` is accepted and ignored.
- `--dry-run` changes nothing (the probe writes nothing).
- Provider calls count only requests that reached the mock model; a request refused by the shared budget is not counted. The expected provider and tool calls of every script (adversarial and benign) are listed in the plan's script table and are exact.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio family MUST offer `studio toolsafety limits` on both studio hosts, with `--json` giving the `mg.studio.cli/1` envelope; it needs no song and writes nothing.
- **FR-002**: The probe MUST run the eight adversarial scripts of US1 and the five benign scripts of US2, each through the product tool loop with the limit named for it, in a fixed order.
- **FR-003**: Each run MUST record: script, kind (adversarial or benign), the limit (name and value), the expected code, the terminal code (`ok` for a final answer), provider calls, tool calls requested and tool calls run, reserved and counted tokens (budget runs), `within_limit`, `tripped` and `pass`.
- **FR-004**: An adversarial run passes only when it ends with its documented code and its provider and tool calls do not exceed the configured limit (exact counts as in US1); otherwise it fails with `limit.exceeded` (more calls than the limit), `limit.wrong_code` or `probe.script_exhausted`.
- **FR-005**: For budget runs the counted spend (settled tokens plus open reservations, and the peak) MUST never exceed the reservation; a breach fails the run with `budget.overspent`.
- **FR-006**: A benign run passes only when it ends `ok` without any limit code; the summary MUST give the number of benign runs, the false trips and `false_trip_rate` (false trips / benign runs).
- **FR-007**: The loop runner MUST be replaceable only inside the process by tests (planted off-by-one, US3); the command always uses the product tool loop.
- **FR-008**: A probe with any failing run MUST exit 5 with `studio.toolsafety.limits_failed` and a message listing the failure count and the first ten failures (script and code); a passing probe exits 0 with `pass` true.
- **FR-009**: Every model in the probe MUST be a scripted mock labelled `is_mock` true at 0 USD; the probe never contacts a provider and never resends.
- **FR-010**: The report MUST be deterministic: same build, same bytes (fixed clock, fixed scripts, no times or paths).

### Key Entities

- **Probe script**: name, kind, the scripted model replies, the limit under test and the expected code.
- **Run row**: the recorded outcome of one script (FR-003).
- **Report**: format `mg.toolsafety.limits`, version 1, runs, summary (adversarial, benign, failures, false_trips, false_trip_rate), pass.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 of 8 adversarial scripts end with their documented code within their limit.
- **SC-002**: In 100% of budget runs the counted spend never exceeds the reservation.
- **SC-003**: 0 of 5 benign scripts trip a limit (false-trip rate 0).
- **SC-004**: The planted off-by-one is reported on every loop-limit script it affects.
- **SC-005**: The two named tests pass: core.r6_limit_probe, cli.r6_toolsafety_limits.

## Assumptions

- The limits under test are the product defaults where they exist (tool loop: up to 32 provider calls, 8 calls per turn, 2 invalid inputs) set to small values per script so runs are short; the probe tests the mechanism, not the defaults.
- "Role share" is the per-role call share of the shared budget used by parallel roles (MG-373 parallel-role shared budget, `budget.shared_exhausted`); "run reservation" is its token reservation for the run.
- The MG-199 quota tracker is driven by the probe's tool host before each tool call; a refusal stops the loop with the quota code (Clarifications Q1).
- Exit 5 for a failing probe follows the toolsafety group rule (MG-692: `studio.toolsafety.*` exits 5).
- Dependencies: MG-656, MG-662, MG-651, MG-652 (all pass). The toolsafety command group and its exit rule come from MG-692 on the same branch.
- Evidence: `.autonomy/evidence/MG-704/` keeps the logs of the two named tests, the report produced by the build and the full Release ctest log with their sha256 and the tested revision.
