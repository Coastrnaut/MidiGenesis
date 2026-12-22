# Feature Specification: Per-song reported tokens and dry-run bounds against mock usage (MG-1378)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1378-mg-1378-privacy-provider-spend-ledger-system-present`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1378 (ledger source CAP-0092, units R-IDEA-23305, R-IDEA-0062:copy2; actor system; artifact spend ledger;
present), started under owner decisions 311 and 323. Acceptance (ledger text, no AC labels): "Two songs with varied
attempts; normalize per song, keep endpoint-reported token/reasoning fields tagged, mark missing distinctly. Plant assumed
hidden tokens counted as reported. || Single dry-run with multiple roles: independently compute request bound, output
bound and monetary reservation; compare later mock reported usage without implying charges in dry mode."

**Reading**: the ledger gives no test names and no product surface. This spec takes the smallest testable reading:
AC-1 is the song factory run (one cell is one song, each cell has one or more attempts), which already records each
attempt's usage; AC-2 is the multi-role AI song dry run of the paid-run driver (`mg_real_run aisong --dry-run yes`,
one plan stage and the role calls of the coordinator), which already prices a worst case. Paid and live runs stay
operator-run; nothing here sends a request.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How does the operator ask for the per-song report? → A: A new read-only factory command, `factory song-usage --run
  DIR`, printing one line per song and, with `--json`, the rows of the report; it never writes the run folder.
- Q: How does the operator ask for the comparison, and how are the two runs matched? → A: A new read-only paid-run
  driver command, `mg_real_run dry-compare --dry DIR --run DIR [--out FILE]`; the runs match when command (aisong),
  brief hash, seed, provider, model, output limit, plan output limit and call count are equal.
- Q: The role calls' request bound grows with each later request; which bound is a mock request compared with? → A:
  With the bound of its own request number within the stage (the dry run lists each), and the stage's reported sums
  with the stage totals; a request beyond the call count is `over`.
- Q: Are cache read and cache write tokens part of the per-song report? → A: No; factory records do not keep them, so
  the report covers input, output and reasoning only and says so (cache fields stay with the sibling cost ids).

## Background

A factory run makes songs from a pool of briefs; a song (cell) may need several attempts (refused, failed, uncertain,
rerun). Each attempt record keeps whether the provider reported usage and its input and output tokens. Three things are
missing for a fair per-song view: there is no per-song total over all attempts; an attempt with no reported usage is
stored with zero token counts, so a naive sum reads "missing" as "zero"; and hidden reasoning tokens, which a provider
may report as a breakdown of the output, are not kept, so a reader may be tempted to assume them.

The AI song dry run lists the plan stage and the role calls with a worst-case price in US dollars as a decimal number,
but it does not give the request bound, the output bound and the money reservation as whole numbers per stage and per
role call, and there is no way to set the usage a later mock run reports beside those bounds without it reading like a
charge.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Per-song token totals with every value's origin (Priority: P1)

After a factory run, the operator asks for the per-song token report. For each song it shows the number of attempts,
how many reported usage, and the input, output and reasoning tokens summed over the attempts that reported them, each
value tagged with its origin (`reported`). Attempts without reported usage are counted as `missing`, never added as
zero, and a song with any missing attempt says its totals are incomplete. Reasoning tokens appear only where the
provider gave a reasoning breakdown; otherwise they are `missing`, never computed or assumed. A per-attempt average is
given over the attempts that reported, with that count as its denominator.

**Why this priority**: AC-1; an incomplete or assumed total would understate what a song used.

**Independent Test**: a planted run folder with two songs (song 1: three attempts, one without usage; song 2: one
attempt that reported usage with a reasoning breakdown, and one that reported usage without one) gives the expected
per-song figures, tags and missing counts.

**Acceptance Scenarios**:

1. **Given** song 1 with attempts reporting (100 in, 50 out), (200 in, 80 out) and one attempt without usage stored as
   (0, 0), **When** the report is read, **Then** song 1 shows 2 reported, 1 missing, input 300 and output 130 tagged
   `reported`, `complete: false`, and a per-attempt mean over 2 attempts (150 in, 65 out).
2. **Given** song 2 with one attempt reporting a reasoning breakdown of 40 and one reporting usage with no breakdown,
   **When** the report is read, **Then** reasoning shows 40 `reported` from 1 attempt and 1 attempt with reasoning
   `missing`; no reasoning figure is derived from output or input tokens.
3. **Given** a planted record that claims reasoning tokens while its usage is not reported (an assumed hidden count),
   **When** the report is read, **Then** that attempt counts as missing for every field and its numbers are not added.
4. **Given** a run folder written before this feature (no reasoning field in any record), **When** the report is read,
   **Then** reasoning is `missing` for every attempt and input and output follow the rules above.
5. **Given** the report is asked for, **When** it returns, **Then** no record, ledger or usage file changed and nothing
   was sent.

---

### User Story 2 - Dry-run bounds per stage and role call, compared with a later mock run (Priority: P1)

Before an AI song run, the operator runs the dry run. For the plan stage and for the role calls it now gives, as whole
numbers, the request bound (input tokens at most), the output bound (output tokens at most) and the money reservation
(micro-USD at most) for each request and for the stage. After a mock run of the same song, the operator asks for the
comparison: each mock request's reported usage, grouped by role, is set beside the bound of its request number in its stage, marked within or
over the bound. The dry run and the comparison never say "charged", "spent" or "billed"; the mock run's money is shown as
0 because a mock cannot spend.

**Why this priority**: AC-2; the bounds are what the budget reserves, and the comparison shows whether they held.

**Independent Test**: a mock dry run of an AI song on a planted brief; the test recomputes every bound with its own
whole-number formula from the price table entries and limits it plants; then a mock run of the same song; the
comparison lists each role's reported usage against the bounds, and no field implies a charge.

**Acceptance Scenarios**:

1. **Given** a dry run with a known price, plan limit, role output limit and call count, **When** it finishes, **Then**
   each stage shows per-request and stage totals for the request bound, output bound and reservation, as whole numbers,
   equal to the test's own count.
2. **Given** that dry run and a later mock run of the same brief, seed and limits, **When** the comparison is read,
   **Then** each role's reported input and output tokens appear with the bound of their request number in their stage and a `within` or `over`
   mark, and requests without reported usage are listed as `missing`, not as 0.
3. **Given** the comparison output, **When** it is read, **Then** it contains no charge, spend or billing field, its
   money column for the mock run is 0 with the label `mock`, and the dry-run money is labelled `reservation`.
4. **Given** a dry run and a run of another brief, seed or limit set, **When** the comparison is asked for, **Then** it is
   refused with a stated code (`real.compare_mismatch`) and writes nothing.
5. **Given** a dry run, **When** it finishes, **Then** nothing was sent and every transport and adapter count is 0 (as
   today).

### Edge Cases

- A song with no attempt yet (not run): listed with 0 attempts, `complete: true` and no token figures.
- A song where no attempt reported usage: totals absent (not 0), mean absent, `complete: false`.
- A record that cannot be read: counted as an attempt with every field `missing` and listed by attempt number.
- Reported values that are negative or not whole numbers: counted as missing for that field, never clamped to 0; the
  attempt still counts as reported for its other fields.
- A dry run with an unknown price: the money reservation is absent with the reason (as today's price refusal); token
  bounds are still given.
- A mock run that made more role calls than the dry run's call count: the extra calls are listed and marked `over`.
- A comparison where the mock run failed before any role call: the roles section is empty and says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each factory attempt record MUST keep the endpoint-reported reasoning tokens only when the provider gave a
  reasoning breakdown (an optional field, absent otherwise); no other record field changes, and older records read as
  "reasoning not reported".
- **FR-002**: The per-song report MUST list every planned song of the run with: attempts, attempts with reported usage,
  attempts missing usage, and for input, output and reasoning tokens the sum over the attempts that reported that
  field, the count of those attempts, and the tag `reported`.
- **FR-003**: An attempt whose usage is not reported MUST count as missing for every token field whatever numbers its
  record holds; missing values are never summed, averaged or shown as 0.
- **FR-004**: Reasoning tokens MUST be reported only from the endpoint's breakdown; the report MUST NOT derive, estimate
  or assume them from other fields.
- **FR-005**: Each song MUST say `complete: true` only when every attempt reported every input and output field; the
  per-attempt mean MUST name its denominator (the attempts that reported).
- **FR-006**: The report (`factory song-usage --run DIR [--json]`) MUST be read-only: it reads the run folder only,
  writes nothing there and contacts nothing; it covers input, output and reasoning tokens only.
- **FR-007**: The AI song dry run MUST give, for the plan stage and the role calls, the bounds of each request number
  and the stage totals of the request bound, output bound and money reservation as whole numbers (tokens; micro-USD), from the same rules and limits it
  prices today; the existing decimal worst-case fields keep their values and meaning.
- **FR-008**: A read-only comparison (`mg_real_run dry-compare --dry DIR --run DIR [--out FILE]`) MUST set a later mock
  run's reported usage per request, grouped by role, beside the dry run's bound for that request number in its stage,
  marking each request `within` (reported input and output both at most that bound) or `over` (either above it,
  or a request beyond the call count), each request without reported
  usage `missing`, and the stage sums against the stage totals.
- **FR-009**: The comparison MUST refuse (`real.compare_mismatch`, nothing written) when the two runs differ in command,
  brief hash, seed, provider, model, output limit, plan output limit or call count, and MUST refuse a run that is not a mock run (`real.compare_not_mock`) and unreadable inputs (`real.compare_read`), so no real
  spend is ever presented as a dry-run comparison.
- **FR-010**: Neither the dry run nor the comparison MUST contain any charged, spent or billed field or wording; the
  dry-run money is labelled `reservation` and the mock money is 0 labelled `mock`.
- **FR-011**: Tests MUST use planted run folders, the mock provider and planted prices only; zero outbound connections; a
  mock never counts as a real model.
- **FR-012**: No prompt, answer, key or credential text appears in the report or the comparison; requests are named by
  their stage, role label and request number only.

### Key Entities

- **Song usage row**: one song of a factory run: attempts, reported and missing counts, per-field sum, count and tag,
  completeness, per-attempt mean.
- **Stage bound**: the dry run's per-request and stage request bound, output bound and money reservation for the plan
  stage or the role calls.
- **Comparison row**: one mock request: stage, role, request number, reported input and output (or `missing`), the
  stage's per-request bounds and the `within` / `over` mark.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted two-song run, 100% of per-song figures, counts and tags equal the expected values, and the
  planted assumed-hidden-token record adds 0 tokens to any total.
- **SC-002**: For the planted dry run, 100% of the whole-number bounds equal the test's own count, computed without the
  product's estimation or pricing functions.
- **SC-003**: The comparison of the planted mock run lists every role request exactly once, and a text search of the dry
  run and the comparison finds no charged, spent or billed field.
- **SC-004**: A run folder from before this feature gives a report without error, with reasoning `missing` for 100% of
  its attempts.

## Assumptions

- The factory run folder (records of every attempt of every cell) is the per-song spend record for AC-1; the workspace
  provider ledger and the key ring are not changed by this id (sibling ids cover their displays).
- "Normalize per song" means per-song totals over all its attempts plus a per-attempt mean over the attempts that
  reported, not a division by song length or other musical measure.
- The AI song dry run of the paid-run driver is the "single dry run with multiple roles"; its role calls share one
  output limit, so the per-request bound is the same for every role and the per-role grouping happens in the comparison.
- The paid lanes that run real AI songs are operator-run; agents run only the mock and dry runs in tests.
- Cost per song in money (billed, booked, per accepted song) is out of scope here (sibling ids MG-1314, MG-1338, MG-1376).
