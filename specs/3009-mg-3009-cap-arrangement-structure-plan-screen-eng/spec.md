# Feature Specification: MG-3009 Arrangement structure on the plan screen: pickups kept, refrain auditioned

**Feature Branch**: `feat/spec-ahead-6` (spec folder `3009-mg-3009-cap-arrangement-structure-plan-screen-eng`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..tasks and analyze only)

**Input**: Ledger acceptance: "pickup and return point kept; refrain auditioned; oracle: pass when this holds; planted run where it does not (test must reject)" (source CX014-0194, capability arrangement-structure on the plan screen). The source text is not in the repository, so this spec fixes a documented lead interpretation (see Assumptions).

**Dependency**: MG-437 section editing (pass) and its panel in the Section inspector; MG-1160 section delete with its pickup notices; MG-500/501/1073 A/B audition. No unpassed predecessor.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead brief): documented reversible defaults, not owner approvals.

- Q: Do the command line and the MCP tools gain the new pickup choice? → A: No, not in this feature; they keep sending requests without it and get today's behaviour; only the Section inspector sets it (a later id may expose it).
- Q: How is Audition refrain reached from the keyboard? → A: A panel button "Audition &refrain" (Alt+R inside the panel; R is free among the panel's mnemonics S, O, D, B, N, H, P, C, T, K, A, M and is not a menu-bar letter); no menu item or global shortcut is added.
- Q: What happens when a move puts the section at bar 1 and its pickup cannot go in front? → A: The pickup notes are dropped from the moved copy and the preview says so in words with their count; the person can cancel; nothing is dropped silently.
- Q: For duplicate, which section's pickup is the return point? → A: The section that follows the inserted copy keeps its own pickup in front of it; the original section and its pickup are unchanged.
- Q: What does B-equal-A mean for the planted audition run? → A: The test compares the two loaded sides; if B's song fingerprint equals A's while the preview changed the song, the run is rejected.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A moved or duplicated section keeps its pickup and the song keeps its way back (Priority: P1)

A songwriter moves the chorus earlier, or duplicates it at the end, in the Section inspector. The melody's pickup notes (the few notes in the last beat before the chorus that lead into it) go with the chorus, so the moved chorus still starts with its lead-in. The section that used to follow the chorus keeps its own pickup at its new position, so the song still finds its way back after the chorus (the return point). The preview says this in words before anything is changed.

**Why this priority**: today a pickup belongs to the bar where it starts, so it stays behind in the previous section; the moved chorus starts without its lead-in and a stray lead-in sits in front of whatever comes next.

**Independent Test**: A fixture song with intro, verse, chorus and bridge, where the melody has a pickup into the chorus and into the bridge. Move the chorus before the verse with notes following the section: the result has the pickup in the last beat before the moved chorus and the pickup into the bridge before the bridge; no lead-in notes remain in front of the section that now sits where the chorus was. The preview lists "pickup into 'chorus' moves with it" and "pickup into 'bridge' stays with 'bridge'". A planted run that leaves the pickups by onset bar (MG-437 behaviour) fails.

**Acceptance Scenarios**:

1. **Given** a pickup into the moved section, **When** the person previews a move or duplicate with notes following the section, **Then** the pickup travels with (or is copied with) the section and the preview names it.
2. **Given** a pickup into the section that followed the moved one, **Then** it stays in front of that section at its new position (the return point is kept).
3. **Given** a locked track holding a pickup, **Then** the edit is refused as a locked change, exactly as other locked notes are.
4. **Given** notes that stay in place, **Then** pickups stay in place too and nothing changes from today.
5. **Given** a section edit from any caller that does not set the pickup choice (the shorten action, the command line, MCP tools, existing tests), **When** it runs, **Then** the result is byte-identical to the result before this feature. Section edits are not stored as requests; stored songs are untouched.

---

### User Story 2 - Audition the refrain in the previewed song before committing (Priority: P2)

Before committing a structure edit, the person presses "Audition refrain" in the Section inspector and hears the refrain (the chorus) in the previewed song, switching between the current song (A, "now") and the previewed result (B, "after the edit") at the same bar, with one bar of lead-in so the pickup is heard. Nothing is committed by listening.

**Why this priority**: AC-1 "refrain auditioned". Hearing the pickup land is how the person judges the move.

**Independent Test**: With a valid preview, Audition refrain loads the A/B audition with A = the current song and B = the preview result, both starting one bar before the first chorus of B, looping the chorus bars; the song and its revision are unchanged afterwards. With no chorus in the song the button is disabled and says why. A planted run that loads B with the current song (not the preview) is rejected because the two sides are identical.

**Acceptance Scenarios**:

1. **Given** a valid preview and a chorus in the result, **When** Audition refrain is pressed, **Then** the A/B audition is loaded with A = now and B = after the edit at the chorus, one bar of lead-in.
2. **Given** the song changes after the preview, **Then** the preview is invalidated, the loaded audition is cancelled with the status "Audition out of date", and Audition refrain is disabled until a new preview.
3. **Given** no section of type chorus (or labelled refrain), **Then** the button is disabled and its text and tooltip say "No refrain in this song".
4. **Given** another A/B audition is loaded elsewhere, **Then** it is cancelled before this one loads (one pair on the transport).

### Edge Cases

- Pickup detection uses the MG-1160 rule: a note starts in the last beat before the section, none earlier in that bar, and one on the bar line; drums are ignored.
- A move to the very start of the song (bar 1): the pickup cannot precede bar 1; its notes are dropped from the moved copy, the preview says so with their count, and the person can cancel.
- A pickup that overlaps another note at the destination is kept and the overlap is listed, as other moved notes are.
- Duplicate copies the pickup in front of the copy; the original keeps its own.
- Resize, split and delete are unchanged by this feature.
- Several sections of type chorus: the first in the previewed result is auditioned.
- The bar before the section has a different length from the section: the edit is refused with the existing metre-varies message, as for other edits over bars of different lengths.
- A refrain that starts at bar 1 has no lead-in bar: the audition starts at bar 1 and the status says "no lead-in bar".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A move or duplicate with notes following the section MUST carry the pickup into the edited section with it (moved for move, copied for duplicate).
- **FR-002**: The pickup into the section that followed the moved section MUST stay in front of that section (the return point).
- **FR-003**: The preview text MUST name each pickup handled and where it went, and the case where a pickup is dropped at bar 1.
- **FR-004**: Locked tracks MUST refuse the edit when one of their pickups would move, with the existing locked-change message.
- **FR-005**: A section edit request without the new pickup choice (stored before this feature, or sent by the command line or an MCP tool, which do not set it in this feature) MUST behave exactly as before; only the Section inspector sets the new choice, by default.
- **FR-006**: The Section inspector MUST offer the button "Audition &refrain" (Alt+R in the panel, Tab reachable, spoken name "Audition refrain"; no menu item or global shortcut) that loads the A/B audition with A = the current song ("now") and B = the preview result ("after the edit") at the first chorus of the result, one bar of lead-in, looping the lead-in bar and the chorus bars.
- **FR-007**: Auditioning MUST NOT change the song, its revision or the preview; a song change cancels the loaded audition and says "Audition out of date".
- **FR-008**: The button MUST be disabled with a stated reason when there is no valid preview or no refrain.
- **FR-009**: Tests run offscreen with a fixture song and no audio device dependence beyond the existing transport stand-in; no provider calls.

### Key Entities

- **Pickup**: per track, the notes in the last beat before a section's first bar that lead into it (MG-1160 rule).
- **Return point**: the start of the section that followed the moved section, with its own pickup.
- **Refrain**: the first section of type chorus (or labelled "refrain") in the previewed result.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture, 100% of pickup notes into the moved section are in its last beat before it afterwards, and 0 lead-in notes remain stranded.
- **SC-002**: 100% of pickup notes into the following section stay in front of it.
- **SC-003**: Replaying 100% of the existing section-edit test requests (without the new field) gives byte-identical results.
- **SC-004**: Audition refrain loads two different sides at the chorus with one bar of lead-in; the song fingerprint is unchanged afterwards.
- **SC-005**: Each planted run (pickups by onset bar; B side equal to A) is rejected.

## Assumptions

- Interpretation (lead default, reversible): "plan screen" is the Section inspector where structure edits are planned and previewed; "pickup and return point kept" is US1; "refrain auditioned" is US2. The source text CX014-0194 was not found in the repository.
- The refrain is the section type chorus or a section label "refrain" (case-insensitive).
- No metric registry rows and no change to what the CHART reads.

## Notes

- Estimate about 4 h (core rule plus request field about 2 h, panel button and audition about 2 h). Proposed split: MG-3009a pickups (US1, Qt-free core) and MG-3009b refrain audition (US2, studio).
