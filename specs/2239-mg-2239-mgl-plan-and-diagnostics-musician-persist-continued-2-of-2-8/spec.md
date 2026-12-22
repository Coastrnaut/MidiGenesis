# Feature Specification: Minimal conflict set for an impossible melody request (MG-2239, AC-1)

**Feature Branch**: `feat/g-findings-2`
**Created**: 2026-12-21
**Status**: Draft
**Input**: Ledger MG-2239 (CAP-0598, actor musician, artifact MGL plan and diagnostics). Built here: AC-1 "When a constraint request cannot be met, the studio reports a minimal conflict set (found with QuickXplain): the smallest group of the musician's constraints that cannot hold together." Test `backlog.cap_0598.ac01_minimal_conflict_set` [fail: "The report lists every constraint, or says only infeasible."]. AC-3 and AC-4 are a proposed split (see Scope).

## Clarifications

### Session 2026-12-21

- Q: Which route reports the conflict set? → A: The MCP `melody.constrained` tool without anchors (the musician's constraint request). The anchored path and the catalogue strategy `beam_search_melody` keep their refusals unchanged.
- Q: How is the set given in an MCP refusal, whose errors are text? → A: In the error text only: "search.infeasible: <existing message>; minimal conflict set: range, end_pitch_class" (names comma-separated, FR-001 order). No new error code or field.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Learn which constraints clash (Priority: P1)

A musician (directly or through an assistant over MCP) asks for a constrained melody: a pitch range, a largest leap, a final pitch class and chord tones on strong beats. When no melody can meet all of them, the refusal names the smallest group of those constraints that cannot hold together, so the musician knows which ones to loosen, instead of a bare "infeasible".

**Why this priority**: it is the whole of AC-1.

**Independent Test**: requests built so that a known group clashes (for example a range holding no pitch of the required final pitch class; a largest leap too small to reach the range's only chord tones) are refused, and the named group equals the expected group; it never lists every constraint when fewer clash; loosening any one named constraint makes the request possible.

**Acceptance Scenarios**:

1. **Given** a request whose range holds no pitch of the final pitch class, **When** it is refused, **Then** the conflict set is exactly {range, end pitch class}.
2. **Given** a request where only the largest leap and the strong-beat chord-tone rule clash, **When** it is refused, **Then** the conflict set is exactly {largest leap, chord tones on strong beats}.
3. **Given** any refused request with a reported conflict set, **When** any one constraint of the set is loosened to its loosest form, **Then** a melody exists (minimality), and with every constraint outside the set loosened the request is still impossible (it is a conflict).
4. **Given** a request that can be met, **When** it runs, **Then** its result is byte-identical to before this feature.
5. **Given** a planted reporter that names every constraint, **When** the test compares it with the expected set, **Then** the test fails (the fail text of the ledger is caught).

### Edge Cases

- The beam search fails although an exact check finds a melody: the refusal says the search found none within its width and names no conflict set (no false conflict).
- A request impossible even with every constraint loosened (for example no pitch of the key in an empty range): the refusal says no constraint set is to blame (the request itself is impossible) instead of naming a set.
- Invalid requests (zero bars, zero notes per beat) keep their existing refusal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a constrained-melody request is refused because no melody meets it, the refusal MUST name a minimal conflict set over the four musician constraints: `range`, `max_leap`, `end_pitch_class`, `chord_tones_on_strong_beats`.
- **FR-002**: The conflict set MUST be found by QuickXplain with an exact feasibility check; a constraint is loosened by giving it its loosest form (range: the whole playable range 21..108; largest leap: 127; end pitch class: any; chord tones on strong beats: off).
- **FR-003**: The set MUST be minimal: loosening any one member makes the request possible; and it MUST be a conflict: with all non-members loosened the request is still impossible.
- **FR-004**: The MCP `melody.constrained` refusal (no anchors) keeps its code `search.infeasible`, and its text adds "; minimal conflict set: <names, comma-separated, in the order above>". The anchored path, the catalogue strategy and the generator function keep their refusals.
- **FR-005**: Requests that can be met, the generator's output and every other refusal MUST stay byte-identical.
- **FR-006**: Edge cases above: beam-search-only failure names no set; an impossible-even-loosened request says so.

### Key Entities

- **Musician constraint**: one of the four named constraints of a constrained-melody request, with its loosest form.
- **Minimal conflict set**: an ordered list of constraint names, minimal and conflicting as in FR-003.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test's planted clashes (at least 3), the reported set equals the expected set in 3 of 3, and never contains all four constraints when fewer clash.
- **SC-002**: For every reported set, each single loosening makes the request possible (minimality) in 100% of cases.
- **SC-003**: The planted every-constraint reporter is caught in 1 of 1 runs.
- **SC-004**: Successful melody results for the existing tests are unchanged.

## Scope

Built: AC-1. Proposed split (not built here): **AC-3** "mgl validate keeps a transposed theme's own key and reports the transposition" (MGL validator and theme model); **AC-4** "the selected instrument and an intentional doubling survive save and reopen" (project persistence and studio). Each is a separate subsystem from AC-1.

## Assumptions

- "The musician's constraints" for AC-1 are the four options of the constrained-melody request; the key, metre, chords and bar span are the musical context, held fixed.
- QuickXplain (Junker, AAAI 2004) returns a preferred minimal conflict for a given constraint order; the order is the FR-001 order.
- Exact feasibility is cheap for these requests: positions are at most a few dozen and pitches at most 88.
