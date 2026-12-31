# Feature Specification: MG-2634 Originality screen as a product command, part 2

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2634-mg-2634-extends-mg-669-originality-screen-as-a-product-comma-36`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2634 (part 2 of 2 extending MG-669): AC-1 all consumers share comparable detectors, with a conflicting case observable per subsystem; AC-2 a distinct selected scope with traceable references, not just a single-score command; AC-3 every public surface inspected for reference-overlap terminology and limits; AC-4 the screen score weights n-grams by commonness (test backlog.r8_361.ac04); AC-5 measured screening error with known labels and uncertainty."

## What is already on main (per AC)

- **AC-4 is met on main.** MG-1242 added the commonness-weighted overlap: with a background corpus every match carries
  `weighted_overlap` (n-gram weight 1 + ln((N + 1) / (df + 1))); without one the report says the weighting is absent.
  Code: `src/analysis/originality_screen.cpp` (the `weightedOverlap` sum and the `weighting` block); tests:
  `cli.screen_weighted` and `core.screen_weighted` (the weighted mode of `tests/core_standalone/screen_modes_check.cpp`). This feature only adds
  the ledger's test name `backlog.r8_361.ac04` over that existing check; no new behaviour.
- **AC-5 is partly met.** MG-3807 publishes, per mode, false hits and misses with their own denominators on planted pairs
  with known labels (`src/analysis/originality_error_rates.cpp`, test `backlog.r8_360.ac05_false_hits_and_misses`). The
  uncertainty of those rates is missing.
- **AC-2 is partly met.** References are already traceable (label, provenance, file, sha256, version, approver;
  MG-669, MG-3807, MG-3808). A screen always covers the whole song; a person cannot screen a chosen part of it.
- **AC-1 and AC-3 are not met.** Several subsystems compare a song with other music (the near-literal screen, the
  transposition- and tempo-invariant batch fingerprint, the near-duplicate representations, the factory catalogue
  likeness, the reference guard), and nothing shows how their answers differ on one pair; no check reads every public
  surface for its overlap wording.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: Which subsystems take part in the detector comparison, and what is each one's own verdict? → A: Every one on main that compares a song's notes with given reference notes: the near-literal screen in its three modes (hit by its own outcome rule), the invariant batch fingerprint (match when similarity is at or above its duplicate threshold 0.8), the interval, contour and onset representations (match when containment of the reference is at or above the screen threshold, as the all-voice mode decides today; corrected at the plan step after reading `src/analysis/originality_screen.cpp`), and the reference guard's note-run check (match on a shared run of 16 notes). The factory catalogue likeness compares songs with the factory's own catalogue through a judge profile, not with a given reference; it is listed as "not applicable" with that reason rather than run.
- Q: How does a person ask for the comparison, the scope and the uncertainty? → A: On `studio screen`: `--compare-detectors`, `--tracks NAME[,NAME]`, `--bars FIRST-LAST` (1-based, inclusive) and `--uncertainty`; each is opt-in and independent. The MCP tool `score.screen` takes the same as optional fields. The bundle export is unchanged.
- Q: Which surfaces does the terminology check read? → A: The `studio screen` catalog entry and a report it writes, the `score.screen` tool description and a report it returns, the bundle's `originality_screen.json`, and the studio page's visible text constants in `src/gui/originality_panel.cpp`; the check reads them as text and runs no GUI.

### Session 2026-12-23

- Q: Where is the factory likeness's place in the comparison stated, and do the exact-copy and unrelated scenarios include it? → A: FR-001 now states it is listed as not applicable (it compares with the factory's own catalogue through a judge profile, not with a given reference); User Story 1 scenarios 1 and 3 speak of every compared subsystem, the factory likeness staying not applicable (reader acac, 2026-12-23, screen-part2.md CHK002, requirements.md #6).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where the detectors disagree (Priority: P1)

The person asks for a detector comparison for one song and one reference. The report lists, for each subsystem that
compares music, its detector name and version, its score and its own verdict (match or no match by its own rule), and
marks the pair as a conflict when the verdicts differ, naming the subsystems on each side.

**Why this priority**: AC-1.

**Independent Test**: a reference phrase copied with a changed rhythm matches in the contour representation, but not in the top-line
near-literal screen or the guard's note run; the interval steps and the invariant fingerprint keep the rhythm and don't match either; the report marks a conflict and names both sides.

**Acceptance Scenarios**:

1. **Given** an exact copy, **Then** every compared subsystem says match (the factory likeness stays not applicable) and there is no conflict.
2. **Given** the re-rhythmed copy, **Then** a conflict is marked with the subsystems on each side.
3. **Given** unrelated music, **Then** every compared subsystem says no match (the factory likeness stays not applicable).

---

### User Story 2 - Screen a chosen part of the song (Priority: P2)

The person screens only some tracks or a bar range. The report states the scope screened (tracks and bars) and the
traceable record of every reference, and a hit outside the scope is not reported.

**Why this priority**: AC-2.

**Independent Test**: a song whose copied phrase sits in bars 9-12 of the lead track is a hit with the scope "lead,
bars 9-12" and clear with the scope "bass" or "bars 1-8".

**Acceptance Scenarios**:

1. **Given** a scope, **Then** the report names it, and only notes inside it are screened.
2. **Given** a scope naming a track that does not exist or bars outside the song, **Then** the request is refused and nothing is screened.
3. **Given** no scope, **Then** the report is byte-identical to today's.

---

### User Story 3 - Every surface says what the screen is and is not (Priority: P2)

A check reads every public surface that reports reference overlap (the studio command's catalog entry and report, the
assistant tool's description and report, the bundle's file, and the studio page's text) and requires that each one
names the detector, states that it is a near-literal screen against the given references only and not a judgement of
overlap risk or merit, and uses none of the fixed list of words that claim more (FR-003).

**Why this priority**: AC-3.

**Independent Test**: the check passes on main and fails when a planted surface drops the statement or uses a listed word.

**Acceptance Scenarios**:

1. **Given** all surfaces, **Then** the check passes.
2. **Given** a surface text with the statement removed or a claiming word added, **Then** the check fails naming the surface.

---

### User Story 4 - Error rates with their uncertainty (Priority: P3)

With the uncertainty request, the screen's error-rate block gives, for false hits and for misses, the count, the
denominator, the rate and a 95% interval (Wilson score interval), and names the labelled planted set they come from.

**Why this priority**: AC-5.

**Independent Test**: the combined mode's published 9 false hits of 100 gives a rate of 0.09 and a 95% interval of
about 0.048 to 0.162.

**Acceptance Scenarios**:

1. **Given** the request, **Then** every rate carries its interval, computed by the stated rule to 1e-9.
2. **Given** no request, **Then** the block is unchanged.

### Edge Cases

- A subsystem that cannot read the pair (for example too few notes for a fingerprint) says "unknown", which is neither side of a conflict.
- A scope with no notes: the screen says "not screened" with the reason.
- A count of 0 or a count equal to its denominator still has an interval (the Wilson interval is defined there).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An opt-in detector comparison MUST report, per subsystem, detector, version, score, its own verdict (match, no match, unknown, not applicable) and a conflict flag with the subsystems on each side. A pair is a conflict when at least one subsystem says match and at least one says no match; unknown and not applicable take neither side. The factory catalogue likeness is listed as not applicable with the reason that it compares with the factory's own catalogue through a judge profile, not with a given reference.
- **FR-002**: An opt-in scope (tracks by name, bar range 1-based and inclusive) MUST limit the screened notes and be named in the report; a note is inside the bar range when its onset lies in it. Refusals, each screening nothing: malformed bar text or a first bar after the last (usage error), a track name not in the song or bars outside the song (validation error naming the scope).
- **FR-003**: A check MUST read every public surface that reports reference overlap for the detector name, the statement and the absence of the claiming words. The fixed list: plagiarism-free, plagiarism free, safe to release, legally, cleared, guaranteed original, copyright-free, no infringement.
- **FR-004**: The ledger test name `backlog.r8_361.ac04` MUST run the existing commonness-weighting check; no screen behaviour changes for AC-4.
- **FR-005**: An opt-in uncertainty request MUST add a 95% Wilson interval to every published error rate.
- **FR-006**: Without the new requests the CLI report, the MCP report and the bundle are byte-identical; the screen's detection, threshold and outcome rules and the published counts are unchanged; offline; no provider.

### Key Entities

- **Detector verdict**: subsystem, detector, version, score, verdict, rule.
- **Conflict**: pair, subsystems saying match, subsystems saying no match.
- **Scope**: tracks, first and last bar.
- **Rate with interval**: count, of, rate, low, high, level 0.95, rule "wilson".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The re-rhythmed copy shows a conflict naming both sides; the exact copy and the unrelated pair show none (backlog.r8_361.ac01_conflict_observable).
- **SC-002**: The scoped fixture is a hit in scope "lead, bars 9-12" and clear in scopes "bass" and "bars 1-8" (backlog.r8_361.ac02_selected_scope).
- **SC-003**: The surface check passes on main and fails on each of three planted surfaces (backlog.r8_361.ac03_surface_terminology).
- **SC-004**: The existing weighting check passes under `backlog.r8_361.ac04`.
- **SC-005**: The combined mode's false-hit interval is 0.048..0.162 to 1e-3 and every interval matches the rule to 1e-9 (backlog.r8_361.ac05_error_uncertainty).
- **SC-006**: Six planted faults (a dropped conflict flag, an unknown counted as no match, a hit outside the scope reported, a surface without the statement, a surface with a claiming word, an interval with its low end above the rate) are each rejected (backlog.r8_361.ac01_planted).

## Assumptions

- The screen, the fingerprints and the likeness checks are not metrics the CHART reads; no metric changes and no registry row is added.
- The listed claiming words are a fixed list in the check; adding a word is a later change.
- Each subsystem's own verdict rule is its existing one (threshold or hold value); nothing is recalibrated.

## Notes

- **Proposed splits** (over about 3 h together): MG-2634a = AC-4 test name and AC-5 intervals (about 1 h); MG-2634b = AC-1 detector comparison (about 2.5 h); MG-2634c = AC-2 scope (about 2 h); MG-2634d = AC-3 surface check (about 1.5 h). The studio page's scope picker is a GUI split for the studio window slot.
