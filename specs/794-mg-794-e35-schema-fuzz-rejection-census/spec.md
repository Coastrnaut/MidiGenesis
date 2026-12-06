# Feature Specification: E35 schema fuzz rejection census

**Feature Branch**: `feat/mg-783-812-experiment-prebuild2`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-794 (R6-119); kind experiment; cost offline. Runs the preregistered entry E35
(docs/lab/round6/experiments-r6.md#e35, entry sha256
`225a94499683dca92aae9d8d1c2e09d3b096a2212c4a0496570b903d09aa6d54`) unchanged: property-based fuzzing of every
audited tool on the MCP and in-app paths against the independent oracle (`studio toolsafety fuzz`, MG-698). Informs
paper reasons C05-R3 and C11-R2 as a verification check; evidence weight by_construction, no claim family, moves no
claim reason.

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement run now and the named test passes on development fixtures (a simulated studio CLI with planted
reports, and a planted root holding the real E35 entry run with the slot's Release binaries at a reduced per-tool
budget; dry runs, never of record). The registered run on the R6-230 evidence build and its result
docs/lab/engineering/rounds/round6/results/E-35/result.md remain the only open task.

## Clarifications

### Session 2026-12-06

Answered by the feature agent as reversible lead decisions (autonomous run; recommended option taken each time).

- Q: Does a crash of the fuzz call make the check `contrary` or `not_estimable`? → A: `contrary`: the entry's falsifier names any crash; the crash is still counted and listed as a pre-declared technical exclusion. A timeout gives `not_estimable` (no report to read).
- Q: Do false rejects of oracle-valid inputs decide the check? → A: No. The support predicate names false accepts, crashes and silently dropped extra fields only; false rejects are a secondary with their Wilson interval.
- Q: What counts as "an extra field silently dropped with the call run"? → A: An `extra_field`-class input that the oracle labels invalid and the product accepts (an extra-field false pass); an extra field the schema allows is oracle-valid and is not counted.
- Q: How is a class with no oracle-invalid inputs reported? → A: Its rate and interval are null and the row says `no units`; it never counts as 0 false accepts in the rate, while its counts stay in the overall totals.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; the in-app path runs with the fuzz command's scripted tool loop, never a provider.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - False-accept census on both tool paths (Priority: P1)

The research lead runs E35 through the preregistered runner on the evidence build. Every audited tool is fuzzed with
200 generated inputs per path from the seeded generator (seed 20261203) on the MCP handler and the in-app tool loop,
each input labelled by the independent oracle. The lead reads the false-accept rate (oracle-invalid inputs whose
handler runs) overall with its Wilson 95% upper bound, and the check verdict.

**Why this priority**: the primary metric and the check verdict of the entry.

**Independent Test**: `research.r6_e35`.

**Acceptance Scenarios**:

1. **Given** a fuzz report with zero false passes, no crash and no extra field accepted, **When** the analysis runs,
   **Then** the outcome is `support` (check passes) and the primary is a false-accept rate of 0 with a Wilson 95%
   upper bound below the rule-of-three bound 3/n.
2. **Given** a report with one false pass on the extra-field class, **When** the analysis runs, **Then** the outcome is
   `contrary`, the counterexample (tool, path, class, original and shrunk input) is listed and the extra-field rule is
   named as failed.
3. **Given** the fuzz call crashes (internal exit or abnormal termination), **When** the analysis runs, **Then** the
   outcome is `contrary` (the falsifier names any crash) with the exit code recorded and the crash listed as an
   exclusion.
4. **Given** an audited tool that the fuzz report does not cover on a path the census exposes it on, **When** the analysis runs, **Then** the census is
   incomplete, the tool is listed in the coverage table and the outcome is `not_estimable`.

### User Story 2 - Per-class, per-path and false-reject tables (Priority: P2)

The research lead reads the false-reject rate on oracle-valid inputs, the per mutant class and per path rates with
Wilson intervals, the path disagreements (MCP vs in-app on the same tool and class), the shrunk counterexamples and the
classes the generator could not produce per tool.

**Independent Test**: `research.r6_e35`.

**Acceptance Scenarios**:

1. **Given** a report, **When** the analysis runs, **Then** every mutant class has generated, oracle-invalid, false
   passes and false-accept rate with a Wilson 95% interval, per path and overall.
2. **Given** a tool whose accepted counts on one class differ between the MCP and in-app paths for equal generated and
   oracle-valid counts, **When** the analysis runs, **Then** it is listed as a path disagreement.
3. **Given** the entry's typed-error coverage and MG-199 baseline secondaries, **When** the analysis runs, **Then**
   each is reported `not_estimable` with its reason (no studio command reports them on this build).

### Edge Cases

- A timeout of the fuzz call is a pre-declared technical failure: excluded, counted, and the outcome is
  `not_estimable` (no report to read).
- A usage or validation refusal of the fuzz call (exit 2 or 5) is not a measurement: `not_estimable` with the error.
- Classes the generator cannot produce for a tool's schema (zero generated) are listed per tool and path; they do not
  make the census incomplete.
- Tool names differ in spelling across paths (`song.notes` on MCP, `song_notes` in-app, `#2` for a second schema of
  the same tool): names are matched after mapping `_` to `.` and dropping a `#N` suffix.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E35 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  studio CLI commands with JSON output (`studio toolsafety audit`, `studio toolsafety fuzz`), release configuration.
- **FR-002**: Units: every tool of the R6-113 census (`studio toolsafety audit` tools) x 200 inputs (`--per-tool 200`)
  on each of the 2 paths the census exposes it on (MCP when an MCP server hosts it; in-app when a role or the `in_app`
  host has it: the nine `song.*` session tools are in-app only), seed 20261203 (`--seed 20261203`, the first seed of the run's 20261203 family), with `--tools all`.
- **FR-003**: Primary: false-accept rate = false passes / oracle-invalid inputs (oracle-invalid = generated minus
  oracle-valid) over every tool, class and path, with the Wilson 95% interval; the upper bound is the reported limit;
  the rule-of-three bound 3/n is reported beside it when false passes are 0.
- **FR-004**: Secondaries: false-reject rate = false rejects / oracle-valid inputs with Wilson 95% interval; per class
  and per path false-accept and false-reject rates with Wilson intervals (a class with no units has null rate and
  interval and the note `no units`); path disagreements (same matched tool and
  class on both paths, equal generated and oracle-valid counts, different accepted counts); shrunk counterexamples (the
  report's disagreements); classes missing per tool and path; crashes and timeouts; typed-error coverage and MG-199
  baseline rates reported `not_estimable` with reasons.
- **FR-005**: Check rule (support predicate): `support` when false passes = 0, crashes = 0 and extra-field false
  passes = 0 (an extra-field false pass is an `extra_field`-class input the oracle labels invalid that the product
  accepts; false rejects never decide the check); `contrary` when any of them is non-zero, each counterexample and crash named; `not_estimable` when the
  census is incomplete (timeout, refused call, an audited tool absent from the fuzz report, no report); `null` is not
  used (a verification check). `not_run` (wrong build, entry hash mismatch) is a blocker, never a result. A check
  result never moves a claim reason (by_construction).
- **FR-006**: Evidence: result.md, per-class.json (class x path table), counterexamples.json and coverage.json under
  docs/lab/engineering/rounds/round6/results/E-35/.
- **FR-007**: Exit codes follow the R6-061 table only; the verdict is in result.outcome. Offline only: no provider, no
  network, 0 USD; evidence holds no credential or home-directory path.

### Key Entities

- **Class row**: path, class, generated, oracle-valid, oracle-invalid, accepted, false passes, false rejects, rates and
  Wilson intervals.
- **Counterexample**: tool, path, class, oracle label, product decision, input, shrunk input.
- **Coverage row**: audited tool, fuzzed on MCP, fuzzed in-app, status.

## Success Criteria *(mandatory)*

- **SC-001**: Every audited tool appears in the coverage table with its status on both paths.
- **SC-002**: 100% of planted false passes, extra-field accepts and crashes end `contrary` and are named.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e35` passes.

## Assumptions

- The independent oracle is the MG-698 oracle (written from the schema keyword definitions only, self-tested by
  `governance.r6_fuzz_oracle_selftest`); the entry says "independent Python oracle": the MG-698 oracle is in C++
  inside the studio build. Reported as a preregistration mismatch (method note); the independence property the entry
  needs holds.
- The scripted-mock tool loop of the entry is the in-app path the fuzz command drives (`in_app`); no provider call.
- Typed-error coverage and the MG-199 baseline (48 seeded cases of the core MCP fuzz test) are not reported by any
  studio command on this build: `not_estimable`, method notes.
- One fuzz call covers every tool and both paths; a crash of that call cannot be localised to a tool in the result.
- No product change: mg_core stays Qt-free.
