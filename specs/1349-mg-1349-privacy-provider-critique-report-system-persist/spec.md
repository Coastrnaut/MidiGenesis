# Feature Specification: Critic schemas kept within the provider's schema limits (MG-1349)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1349-mg-1349-privacy-provider-critique-report-system-persist`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1349 "Privacy/provider: critique report, system: persist" (source CAP-0063, unit RR17-0010, drafted by
engineering, no predecessors), started under owner decisions 311 and 323. AC-1: keep the critic schema within the
provider limit: an unsupported keyword fails a test naming the schema path. Test
`backlog.cap_0063.ac01_keep_critic_schema_within_provider_l` [fail: planted critic schema where the step is skipped, so
"unsupported keyword fails test naming schema path" does not hold].

## Background

The critic and critique roles ask a model for structured replies, and the system persists those replies as critique
reports (the critic's MGL diff of the independent critic, and the critique rounds of the durable critique loop, which
may call three read-only evaluation tools). When a provider decodes under a schema, it accepts only a documented subset
of schema keywords and limited numbers of optional and union-typed fields. A schema outside that subset is refused by
the provider after a paid round trip; a real run on 2026-12-03 met exactly this (an array length limit in the critic
schema was refused with an error). Today the send paths check the schema just before sending and refuse locally, so
nothing is sent, but that is found only at run time; the critic diff schema alone is checked in one test. Nothing
checks, before release, every critic schema whose replies become a persisted critique report, and nothing would notice
if that check were skipped.

This feature adds one list of the critic and critique schemas that can reach a provider and one test that runs each
through the provider-limit check, failing with the schema's name and the path of the unsupported keyword. A planted
schema with an unsupported keyword proves the test fails when it should, and a planted run with the check step skipped
proves that skipping it is detected. No provider is contacted.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How does the test know the list matches the schemas the send paths really use? → A: The list is built from what the
  parts of the program that make the requests really produce (the critic diff request's reply schema and the input schema of each tool the critique tool set offers); the
  test compares the critique tool names with the list's tool entries, so a new tool or reply schema without an entry fails.
- Q: Should the published critique report format get a provider-safe version now? → A: No; it is listed as
  validation-only. A projection is a separate feature if a send path ever needs it.
- Q: What exactly is the "step skipped" planted case? → A: The test runs the planted schema once through a run with the
  provider-limit step replaced by a step that accepts everything, requires 0 findings there, and requires the finding
  with the real step; it prints its pass line only when both hold.
- Q: Is it one test or several? → A: One test with the ledger's exact name,
  `backlog.cap_0063.ac01_keep_critic_schema_within_provider_l`, running the real list, the planted defects and the
  step-skipped case in one program run.
- Q: Where does the list live? → A: In the program's core, beside the parts that make the critic requests (the place is
  in plan.md), as one read-only list, so tests and any future caller read the same list; no send path calls it or changes.

### Session 2026-12-25

Checklist repair (requirements review of 2026-12-25, gate 6). The answers write down what is built at c4f3744e99; each is a
reversible lead decision (no one asked).

- Q: What path does a failure name when a limit applies to the whole schema, such as too many optional fields? → A: The
  path `/` (the whole schema), followed by the limit exceeded; as built the planted case reports
  `planted.size:/: 25 optional parameters exceed the limit of 24`. So every planted defect names the schema and a path, and
  a whole-schema limit also names the limit (FR-003, US2 scenario 3, SC-002).
- Q: How are the code places said for a reader without programming? → A: "the program's core", "one test" and "the parts
  of the program that make the requests" replace the library, test-runner and builder names; the places stay in plan.md.
  No requirement changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every critic schema sent to a provider is inside the limits (Priority: P1)

Before a release, the test lists every critic and critique schema that a send path can hand to a provider (the critic's
MGL diff reply and the input of each critique evaluation tool) and runs each through the provider-limit check. All of
them pass today.

**Why this priority**: AC-1; a schema outside the limits costs a refused paid round trip or a stopped critique.

**Independent Test**: the test reports each listed schema with its result, and passes only when every one is inside the
limits and the list matches the schemas the send paths actually use.

**Acceptance Scenarios**:

1. **Given** the current critic and critique schemas, **When** the test runs, **Then** each is reported inside the limits
   and the test passes.
2. **Given** a critique tool added to the tool set without a list entry, **When** the test runs, **Then** it fails
   naming the missing schema.
3. **Given** the published critique report format, which is used to validate stored reports and is never sent for
   constrained decoding, **When** the test runs, **Then** it is listed as validation-only and is not required to be
   inside the limits.

---

### User Story 2 - An unsupported keyword fails naming the schema and path (Priority: P1)

A developer adds a keyword the provider does not accept (for example an array length limit) to a critic schema. The test
fails and its message names the schema and the exact path of the keyword, so the fix is obvious.

**Why this priority**: the acceptance's wording: the failure must name the schema path.

**Independent Test**: a planted copy of the critic diff schema with one unsupported keyword at a known path fails with a
message containing the schema name and that path.

**Acceptance Scenarios**:

1. **Given** the critic diff schema with an array length limit planted on its list of changes, **When** the test runs on
   it, **Then** it fails with a message naming `critic.mgl_diff` and the path `/changes`, and the keyword.
2. **Given** a critique tool input schema with a planted numeric limit on one parameter, **When** the test runs, **Then**
   it fails naming the tool's schema and the parameter path.
3. **Given** a planted schema with more optional fields than the provider allows, **When** the test runs, **Then** it
   fails naming the schema, the path `/` of the whole schema and the limit exceeded.

---

### User Story 3 - Skipping the check is detected (Priority: P2)

The planted failure of the acceptance: if the provider-limit step were skipped, the planted unsupported keyword would
pass silently. The test runs that planted case itself and requires that a run without the step does not report the
keyword, so it can prove that its own pass depends on the step.

**Why this priority**: it shows the test cannot pass vacuously.

**Independent Test**: the planted unsupported schema run with the step skipped yields no finding, and the test reports
that the step-skipped run would have let it through; the real run with the step yields the finding.

**Acceptance Scenarios**:

1. **Given** the planted schema and the check step skipped, **When** the planted mode runs, **Then** no finding is
   produced, and the test records "step skipped: planted keyword not reported" as the expected failure of the check.
2. **Given** the planted schema and the step in place, **When** it runs, **Then** the finding names the schema path.

### Edge Cases

- A schema reached through a local reference is reported with the reference in its path, as the check already does.
- A recursive or unresolvable reference fails with its own reason, naming the schema.
- A critic schema with no unsupported keyword but too many union-typed fields fails naming the limit.
- A send path that builds its schema at run time from the song (none today) must still be listed; the test builds it
  from a planted song.
- The published critique report format (`midigenesis.critique` version 1) keeps its stricter validation keywords; it is
  never sent for constrained decoding. If a send path starts sending it, the existing local refusal stops the send; the change
  that starts sending it adds a provider-safe projection to the list (FR-004).
- Persisted critique reports are unchanged: older stored reports read as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST keep one list of every critic and critique schema that a send path can hand to a provider,
  each with a stable name, its role (reply format or tool input) and whether it is sent or validation-only.
- **FR-002**: A test MUST run every sent schema in the list through the provider-limit check and fail when any is
  outside the limits.
- **FR-003**: Each failure MUST name the schema and the path of the offending keyword, in the form
  `<schema name>:<path>: <reason>`; for a limit on the whole schema the path is `/` and the reason names the limit
  exceeded.
- **FR-004**: The test MUST fail naming the schema when the critique tool set offers a tool that has no list entry, or
  the critic diff request's reply schema is missing from the list (the list is compared with what the parts of the
  program that make those requests really produce). A new kind of critic request is added to the list in the same change that adds it.
- **FR-005**: A planted copy of a listed schema with one unsupported keyword MUST make the check fail naming that
  schema and path.
- **FR-006**: The test MUST also run the planted schema with the check step skipped and require that no finding is
  produced then, proving that its pass depends on the step.
- **FR-007**: No schema, send path, persisted critique report or stored record changes; the existing local refusal
  before sending stays as it is.
- **FR-008**: The test makes zero outbound connections and uses no model; it builds requests and tools only and never
  calls a tool. Its output carries schema names, paths and reasons only, never prompt text or song content.

### Key Entities

- **Critic schema entry**: name (for example `critic.mgl_diff`, `critique.tool.evaluate_metrics`), role (reply or tool
  input), sent or validation-only, and the schema itself as the program makes it.
- **Limit finding**: schema name, path, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of critic and critique schemas sent to a provider are in the list and inside the limits.
- **SC-002**: Each planted defect (unsupported keyword in a reply schema, in a tool schema, too many optional fields)
  fails naming the schema and path (`/` for the whole-schema limit, with the limit) in 100% of runs.
- **SC-003**: The step-skipped planted run produces 0 findings and is reported as the detected failure case.
- **SC-004**: All existing critic, critique and structured-reply tests pass unchanged.

## Traceability

- AC-1 "keep critic schema within provider limit" → User Story 1, FR-001, FR-002, FR-004, SC-001.
- AC-1 "unsupported keyword fails test naming schema path" → User Story 2, FR-003, FR-005, SC-002.
- AC-1 planted fail "step skipped" → User Story 3, FR-006, SC-003.

## Assumptions

- The provider limits are the documented subset the system already encodes for constrained decoding; this feature does
  not change them.
- "Critique report" means the persisted results of the critic diff and the critique rounds; the schemas that shape those
  replies are the ones in scope. Other role schemas (song plan, role results) are covered by their own tests.
- The test name is the one the ledger's acceptance gives, truncated as written there.
