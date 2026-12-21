# Feature Specification: An originality alert names both passages, the feature, the reference set, the threshold and the stage (MG-3348)

**Feature Branch**: `feat/g-critique-5`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3348, full-review group DRAFT-07a (started under owner decision 323), ten asks with one text
(R-B-0005, CX007-0033, CX012-0046, CX012-0248, CX013-0272, CX014-0218, CX016-0248, CX016-0335, CX017-0042,
codex-wave-019:31): "alert shows both passages, feature, reference set, threshold and stage".

## Clarifications

### Session 2026-12-21

Answered by the agent with the recommended option under the owner's standing rule for routine, reversible choices.

- Q: Which callers name a stage in this feature? → A: `studio screen` ("studio screen"); the core builder takes any stage name of 1..64 bytes so the MCP tool, the bundle export and the studio panel can use it later without a contract change. Wiring them is out of scope here.
- Q: Does `--alerts` work in every screen mode? → A: Yes; every mode lists matches, and alerts are built from them; all_voice representation entries and combined spans are not matches and give no alert of their own.
- Q: Where do the alerts go in the command result? → A: Under one new top-level key `alerts` (schema `mg.screen.alerts/1`), added only with `--alerts`.

## Scope of this feature

The near-literal originality screen (MG-669, with MG-1243 shared runs and MG-1244 located passages) is the product's
alert about a song sharing material with a reference. Its report already holds the pieces, spread over the report: each
match names its source and tracks, an overlap, a shared run and, when located, a song span and a reference span; the
threshold and the sources are listed elsewhere in the report; and the report never says which stage ran it. No passed
feature gives a person one alert that carries all five items together, and none names the stage. All ten asks (same
text) are built here; none is met by an earlier feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One alert says everything needed to judge it (Priority: P1)

A musician screens a song against references with `studio screen --alerts`. Each hit comes as one alert that names the
song passage (track, bars, ticks), the reference passage (source, track, bars, ticks), the feature that fired (the
top-line 6-note sequence overlap with its value, or the shared exact run with its notes and beats), the reference set
screened (every label with its provenance), the threshold with its status, and the stage that ran the screen. The musician
does not need to read the whole report to understand why the alert fired.

**Why this priority**: It is the whole acceptance (all ten asks).

**Independent Test**: The screen fixture (song against itself, a transposed copy and an unrelated piece) with `--alerts`:
two alerts (self and transposed), each naming both passages with bars and ticks, the feature and its value against the
threshold 0.35 (uncalibrated), the three references with provenance, and the stage "studio screen". The unrelated
reference alone gives no alert. A planted alert missing any of the five items is rejected by the test's check.

**Acceptance Scenarios**:

1. **Given** a screen with hits, **When** alerts are asked for, **Then** there is one alert per hit match, and each names both passages, the feature, the reference set, the threshold and the stage.
2. **Given** a hit whose passage could not be located (no exact shared run), **When** alerts are built, **Then** the alert still names both sides by track and says the passage was not located, with the report's reason; it never invents bars.
3. **Given** a screen with no hits, **When** alerts are asked for, **Then** the alert list is empty and the reference set, threshold and stage are still stated.
4. **Given** the same command without `--alerts`, **When** it runs, **Then** its output is byte-identical to before this feature.

### Edge Cases

- A match that hits on both rules (overlap and shared run): one alert naming both features.
- A combined-mode match below the minimum span: not a hit, so no alert.
- A caller-set threshold: the alert names it with status "caller_set".
- No sources (outcome not_screened): no alert; the reference set is empty and said so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For a screen report, the alerts MUST hold exactly one alert per match with `hit` or `run_hit` true, in the report's match order.
- **FR-002**: Each alert MUST name the song passage (track, first and last bar, start and end tick) and the reference passage (source label, track, first and last bar, start and end tick); when the report did not locate the passage, both sides name their track and the passage is "not located" with the report's reason.
- **FR-003**: Each alert MUST name the feature or features that fired: "top-line 6-note sequence overlap" with its value, and/or "shared exact run" with its notes and beats against the run rule's minimum.
- **FR-004**: Each alert and the alert set MUST name the reference set: every screened source label with its provenance, and their count.
- **FR-005**: Each alert MUST name the threshold value and its status (uncalibrated or caller_set).
- **FR-006**: Each alert MUST name the stage that ran the screen, given by the caller as 1..64 bytes without control characters (`studio screen` for the command); an empty or longer stage is refused.
- **FR-007**: Each alert MUST carry one plain-English line with all five items.
- **FR-008**: `studio screen` MUST add the alert set to its result only when `--alerts` is given; without it the output stays byte-identical.
- **FR-009**: The alerts MUST be read-only, deterministic and offline, and MUST NOT claim overlap risk or merit (the screen's own statement is kept).

### Key Entities

- **Alert**: one hit with both passages, feature(s), reference set, threshold and stage.
- **Alert set**: the stage, reference set, threshold and the list of alerts.

## Success Criteria *(mandatory)*

- **SC-001**: On the screen fixture, 100% of hit matches yield an alert and 0 non-hit matches do.
- **SC-002**: 5 planted alerts, each missing one of the five items, are each rejected by the test's completeness check.
- **SC-003**: The default `studio screen` output equals its existing golden byte for byte.

## Assumptions

- The originality screen is the product's alert about shared material; "stage" is where in the work the screen ran, named by its caller.
- The alert restates the report; it does not compute any new measurement.
