# Feature Specification: Unreported token usage counted at its limit (MG-1372)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1372-mg-1372-privacy-provider-song-workspace-system-measure`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1372 (source CAP-0086, unit P-E-0079 from the engineering bug audit, finding F5-12; nearest MG-106;
started under owner decisions 311 and 323). Capability: "measure unreported token usage limit" for the system on the song
workspace's composition session. Behaviour: unreported calls are counted at their maximum tokens; "not reported" is
shown. Ledger acceptance: "Two unreported responses with maximum 1024 each produce conservative bound 2048 and explicitly
unknown observed tokens. Compare independent provider usage when available. Plant reporting bound as actual." Test name
from the ledger source: `backlog.cap_0086.ac01_measure_unreported_token_usage_limit`.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization (decisions
311 and 323), not owner approvals.

- Q: Which maximum is added for an unreported call: the role's output-token budget or the limit actually sent on that
  request? → A: The limit actually sent on the request, after every clamp (role budget, provider capability, loop
  remainder); the role budget is used only when a request was sent with no limit (Edge Cases).
- Q: Is the measure kept only for the whole session or also per role? → A: Both: each role's provenance record gains the
  unreported count and its bound (written only when the count is above 0, so older records are unchanged), and the session
  summary is the sum over roles.
- Q: How is "explicitly unknown" stored in the session record? → A: A new observed-total field that is null when any sent
  call was unreported and the number otherwise; the existing `output_tokens` field keeps the reported sum unchanged.
- Q: Does the bound also cover input tokens? → A: No; this id measures output tokens only (the ledger text and finding
  F5-12). Input-token accounting is MG-1374's (its AC-3 compares estimated and reported input) and is not planned here.
- Q: Where do independent figures come from in the tests? → A: Planted figures with a source label (at most 64 bytes of
  letters, digits, spaces and `.-_`); no provider or ledger is contacted to obtain them.

## Background

A composition session (the coordinator that runs the roles of one song) keeps a usage summary: provider calls, input
and output tokens, and whether any usage was reported. Today a call whose provider did not report usage adds nothing to
the output-token total, and the "not reported" hint disappears as soon as any one call of the session did report usage.
So a session with two unreported calls of up to 1024 output tokens each shows 0 output tokens, and a session that mixes
reported and unreported calls shows only the reported part with no hint that more may have been used. The tool-loop path
already charges an unreported turn at its whole allowance inside its own loop guard, and the workspace provider ledger
charges an attempt without usage at its reservation, so the session summary is the one place that undercounts.

## Who runs what

- Everything here is system behaviour inside a session and its tests. Tests use scripted (mock) providers only; mocks
  never count as real models. Live and paid sessions stay operator-run and are not part of this feature's checks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Unreported calls give a conservative bound and an unknown observed count (Priority: P1)

A session's roles call a provider that does not report usage. The session's usage summary keeps three separate
figures: the reported output tokens (the sum of what the provider reported), a conservative output-token bound (reported
plus, for every sent call without reported usage, that call's maximum output tokens), and the number of calls without
reported usage. When at least one sent call did not report usage, the observed total is shown as unknown, never as a
number, and the bound is shown as a bound, never as usage.

**Why this priority**: the ledger acceptance; a 0 for an unknown amount reads as "nothing was used".

**Independent Test**: a session with a scripted provider that never reports usage, two roles, one call each, maximum
1024 output tokens per call: the bound is 2048, the unreported count is 2 and the observed output tokens are unknown.

**Acceptance Scenarios**:

1. **Given** two sent calls with no reported usage and a maximum of 1024 output tokens each, **When** the session ends,
   **Then** the summary shows bound 2048, 2 calls without reported usage, and observed output tokens unknown.
2. **Given** one call that reported 300 output tokens and one unreported call with a maximum of 1024, **When** the session
   ends, **Then** the bound is 1324, the unreported count is 1, the reported part (300) is shown as "reported so far" and
   the observed total is unknown.
3. **Given** every call reported usage (for example 300 and 200), **When** the session ends, **Then** observed is 500,
   the bound equals 500, the unreported count is 0, and nothing says "not reported".
4. **Given** a call refused before anything was sent (budget, policy or cancel before the request), **When** the session
   ends, **Then** it adds nothing to the bound and is not counted as unreported.

---

### User Story 2 - Compare with an independent usage figure when one is available (Priority: P1)

After a session, a separate record of the same calls may exist: the workspace provider ledger's settled attempts for the
session, or a provider's own usage figure entered later. The system compares the session's measure with that figure and
says whether they agree: the independent figure must lie between the reported part and the bound. When no independent
figure exists, the comparison says "not available" and claims nothing.

**Why this priority**: the ledger acceptance asks to compare independent provider usage when available; a bound that the
independent figure exceeds is wrong and must be visible.

**Independent Test**: one measure (reported 300, bound 1324) compared with independent figures 300, 900, 1324, 1500 and
none gives agrees, agrees, agrees, above_bound and not_available; a figure of 200 gives below_reported.

**Acceptance Scenarios**:

1. **Given** a measure with reported 300 and bound 1324 and an independent figure of 900, **When** compared, **Then** the
   result is `agrees` and names the independent source.
2. **Given** the same measure and an independent figure of 1500, **When** compared, **Then** the result is `above_bound`.
3. **Given** the same measure and an independent figure of 200, **When** compared, **Then** the result is
   `below_reported`.
4. **Given** no independent figure, **When** compared, **Then** the result is `not_available` and no agreement is claimed.

---

### User Story 3 - A bound reported as actual usage is caught (Priority: P2)

A stored session record whose usage block reports the bound as if it were actual usage (the reported output figure equals the bound and
usage marked reported, although calls without reported usage exist) is refused by the record check with a named
problem, so such a record never passes as measured usage.

**Why this priority**: the planted fault of the acceptance ("reporting bound as actual").

**Independent Test**: the record check run on the planted record names `bound_as_actual`; on a correct record it names
no problem.

**Acceptance Scenarios**:

1. **Given** a usage block with 2 unreported calls, reported output 2048, bound 2048 and usage marked reported, **When** checked, **Then** the
   problem `bound_as_actual` is named.
2. **Given** a usage block whose bound is below the reported output figure, **When** checked, **Then** the problem
   `bound_below_reported` is named.
3. **Given** a usage block written before this feature (no bound and no unreported count), **When** checked, **Then** no
   problem is named and it reads as before (old route: unknown bound, not a failure).

### Edge Cases

- A call without a maximum output limit cannot occur in the role path (every request carries one); if a request reaches
  the provider with a maximum of 0, the bound uses the role's output-token budget for that call.
- Tool-loop turns: each sent turn without reported usage adds its own sent limit to the bound. Turns replayed from a
  durable loop record were sent by an earlier run: when the replayed loop reports no usage, each replayed turn adds the
  loop's per-turn limit of the current request (the role's output limit) to the bound and counts as unreported; when it
  reports usage, they add nothing beyond that usage.
- A failed-after-send call without usage (for example a timeout after the request) is counted as unreported at its
  maximum; a failure before sending is not.
- Mock providers: their calls are measured the same way and labelled mock in the session record; a mock measure is never
  presented as model usage.
- The existing `output_tokens` figure of the session record keeps its meaning (the sum of reported output tokens); the new
  figures are added beside it, so stored records and readers of the old figure are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every call sent to a provider whose response did not report usage, the session MUST add the output
  limit actually sent on that request to a conservative output-token bound and count the call as unreported; each role's
  record keeps its own count and bound (written only when the count is above 0) and the session sums them.
- **FR-002**: The session's usage summary MUST keep reported output tokens (sum of reported values), the bound (reported
  plus the unreported calls' maximums) and the unreported call count as three separate figures.
- **FR-003**: When the unreported count is above 0, the observed output tokens MUST be presented as unknown (the stored
  record's observed-total field is null) and the record MUST keep the unreported count even if other calls reported
  usage, so every reader can say "including N call(s) without reported usage"; the studio window's budget line that shows
  it is a GUI split (Assumptions).
- **FR-004**: Calls refused or failed before anything was sent MUST add nothing to the bound and MUST NOT be counted as
  unreported.
- **FR-005**: The system MUST compare a session measure with an independent usage figure when one is supplied (its value
  and its source label) and return `agrees` (reported part <= figure <= bound), `above_bound`, `below_reported`, or
  `not_available` when no figure is supplied; the comparison sends nothing and reads stored figures only.
- **FR-006**: A record check MUST name `bound_as_actual` when a usage block has unreported calls (count above 0) but
  presents a number as its observed total, or a reported output figure that reaches the bound (with at least one
  unreported call of limit 1 or more, a correct record's reported figure is always below its bound), and
  `bound_below_reported` when the bound is lower than the reported output figure.
- **FR-007**: The existing session record fields (`tokens_reported`, `input_tokens`, `output_tokens`) MUST keep their
  meaning and values; the new fields are additions, and a record without them takes the old route (no bound known,
  treated as before).
- **FR-008**: This feature MUST NOT change when a session stops for its output-token budget; the session stop keeps
  using the reported tokens as today (see Assumptions and the proposed split).
- **FR-009**: Tests make zero outbound connections; scripted providers only; no credential is read.
- **FR-010**: The bound covers output tokens only; input tokens keep today's reported sum.
- **FR-011**: An independent figure's source label MUST be 1..64 bytes of letters, digits, spaces and `.-_`; any other
  label is refused and the comparison is `not_available`.

### Key Entities

- **Session usage measure**: reported output tokens (reported sum), the observed total (unknown when any call is unreported), whether all sent calls reported, the output-token
  bound, the unreported call count.
- **Independent usage figure**: one output-token value with a source label (for example "workspace provider ledger" or
  "provider usage page, entered").
- **Usage comparison**: the verdict (`agrees`, `above_bound`, `below_reported`, `not_available`) with the figures compared.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Two unreported calls with a maximum of 1024 each give a bound of exactly 2048, an unreported count of 2 and
  an unknown observed figure in 100% of runs.
- **SC-002**: For the six cases of User Story 2 (independent figures 300, 900, 1324, 1500, 200 and none) the comparison verdicts are exactly as listed (6 of 6).
- **SC-003**: The planted "bound reported as actual" record is caught every time, and 0 of these records are flagged:
  the three session records of User Story 1 (scenarios 1-3) and one record written before this feature.
- **SC-004**: Stored session records written before this feature read back with identical values for every existing
  usage field.

## Traceability

- "Two unreported responses with maximum 1024 each produce conservative bound 2048 and explicitly unknown observed
  tokens" -> User Story 1, FR-001..FR-004, SC-001. "Compare independent provider usage when available" -> User Story 2,
  FR-005, SC-002. "Plant reporting bound as actual" -> User Story 3, FR-006, SC-003. Old route -> FR-007, SC-004.

## Assumptions

- "Song workspace" in the capability label is the song's composition session and its stored session record; the
  workspace provider ledger already charges unreported attempts at their reservation and is not changed here.
- Smallest testable reading of "measure": the bound is measured and shown; making the session's own output-token stop
  use the bound would change when sessions stop (and every mock session, whose scripted providers do not report usage)
  and is proposed as a separate id rather than done here (FR-008).
- The independent figure is supplied by its reader (a lane tool, the studio or a test); wiring a specific source into a
  command is out of scope here.
- The studio window's budget line ("output tokens X/8192 (not reported)") is a GUI split for the studio window slot.
