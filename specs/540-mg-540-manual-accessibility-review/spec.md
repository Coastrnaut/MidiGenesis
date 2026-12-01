# Feature Specification: MG-540 Manual accessibility review

**Feature Branch**: `540-mg-540-manual-accessibility-review`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-540 Manual accessibility review: Prepare owner Narrator and high-contrast walkthrough. Acceptance: Actual results only if observed; remaining limitations listed."

**Dependency and divergence**: Depends on MG-539 and builds on the MG-315 evaluation protocol (walkthrough W7,
accessibility checks A1..A8, record form, forbidden wording) and the accessibility features MG-527..MG-539. The
walkthrough itself is owner-only real validation: no agent performs it or reports its result.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. Owner blocker by design:
the walkthrough results (owner-only real validation).

- Q: Where do the review document and its records live? → A: `docs/round3/evaluation/accessibility-review.md`; records in `docs/round3/evaluation/records/` named `NR<n>-YYYY-MM-DD.md` (Narrator) and `HC<n>-YYYY-MM-DD.md` (high contrast), next to the MG-315 W records.
- Q: Which shell does the expected-announcement table describe? → A: The Studio 2.0 shell for the journey pages; window-level controls (menus, docks, keyboard reference) are checked in both shells.
- Q: Should the studio start following the Windows contrast theme in this feature? → A: No behaviour change here; the gap is listed as a design limitation for the MG-541 gate to weigh.
- Q: What makes a record valid? → A: The MG-315 record fields; status performed needs performer role `owner` (or `P<n>` with consent `C<n>`), an ISO date and a 7-40 character hexadecimal source revision; otherwise the script stays pending.
- Q: Does this feature change the MG-315 protocol's A1..A8 results? → A: No; the protocol keeps them pending, and the review document links each script to the A and W IDs it would record.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The owner can run a Narrator walkthrough without preparation (Priority: P1)

The project owner starts Narrator and follows short scripts through the studio's main journeys (first song, track list
and piano-roll note list, proposal review, alerts, keyboard reference). Each step says what to press and what the
studio is expected to announce, so the owner can write down what actually happened.

**Why this priority**: The acceptance requires a prepared owner walkthrough; without exact steps and expected
announcements the owner's observations are not comparable or repeatable.

**Independent Test**: Every script step names a key and an expected spoken name/role taken from the live studio; an
automated check fails when the studio's names and roles drift from the scripts.

**Acceptance Scenarios**:

1. **Given** the review document, **When** the owner opens a Narrator script, **Then** it lists preconditions, numbered steps with keys, the expected name and role of each control reached, and a record form.
2. **Given** a control's accessible name changes in the studio, **When** the automated check runs, **Then** it fails and names the control.

---

### User Story 2 - The owner can run a high-contrast walkthrough (Priority: P1)

The owner turns on the studio's High contrast theme and a Windows contrast theme and checks that text, focus,
selection, track identity, ghost notes, proposals and alerts stay visible and are not told by colour alone.

**Independent Test**: The script names the theme switches (View > High contrast; Windows Settings > Accessibility >
Contrast themes, or left Alt + left Shift + Print Screen) and what to look at; automated contrast and non-colour
results it relies on are cited as automated evidence, not as the owner's result.

---

### User Story 3 - Only observed results are reported; limitations are listed (Priority: P1)

Every script and check stays "pending" until a record file with the owner role, a date and a source revision exists.
The document lists the known remaining limitations (found by automation or by design) so the owner knows what is not
covered.

**Independent Test**: A structure checker fails when a script is marked performed without a matching record, when a
record lacks performer, date or revision, when a compliance claim appears, or when the limitations list is empty.

### Edge Cases

- Narrator is unavailable or behaves differently on the owner's Windows build: the record says "not performed (reason)" or notes the build; never "pass".
- The owner performs only part of a script: the record lists the steps done; the remaining steps stay pending.
- The studio changes after a record: the record keeps its source revision; the script shows the revision it was written for.
- A record written by someone other than the owner needs a pseudonym and a consent record (MG-315 rules).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review document MUST contain Narrator scripts covering: the first-song journey (MG-539), the track list and the layered piano-roll note list (MG-530/531), proposal review with approve and reject (W3), save-failure and approval alerts (MG-537) and the keyboard reference (MG-538).
- **FR-002**: The review document MUST contain high-contrast scripts for the studio's High contrast theme and for a Windows contrast theme while the studio runs, covering text, focus indicator, selection, track identity, ghost layers, proposals and alerts.
- **FR-003**: Each script MUST list preconditions, numbered steps with the keys to press, expected results, the related MG-315 IDs (W7, A3..A6, A8) and features, evidence class owner-walkthrough and status pending.
- **FR-004**: An expected-announcement table MUST list, for each control the Narrator scripts reach, its object name, accessible role and accessible name; an automated test MUST compare the table with the live studio (both shells where the control exists) and fail on any difference.
- **FR-005**: The document MUST provide a record form per script (reusing the MG-315 fields) and a records naming rule; results MUST stay pending unless a record file with performer role, date and source revision exists.
- **FR-006**: The document MUST list remaining limitations, including automated findings not yet fixed, platform limits (Narrator versions, no automated screen-reader run) and design gaps.
- **FR-007**: A structure checker MUST reject: a performed status without a valid record, records missing required fields, compliance or verification claims (e.g. "WCAG compliant", "fully accessible", "Narrator verified"), forbidden MG-315 wording, and an empty limitations list; it MUST have a negative self-test.
- **FR-008**: Automated evidence cited in the document (contrast audit, non-colour cues, focus traversal, naming, first-run journey) MUST be labelled automated.

### Non-functional requirements

- **NFR-001**: Nothing in the review document or code claims an observed Narrator, high-contrast or human result.
- **NFR-002**: No network, no telemetry; the document contains no personal data or user-profile paths.

### Key Entities

- **Walkthrough script**: id (NR1.., HC1..), title, preconditions, steps, expected results, MG-315 links, features, evidence class, status.
- **Expected announcement**: object name, role, accessible name, script ids.
- **Record**: walkthrough id, status, performer role, date, source revision, build, Windows build, observations, issues.
- **Limitation**: id, description, source (automated finding, platform, design), owner feature.

### Non-goals

- Performing the walkthrough. Automating Narrator. Any conformance statement.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of controls in the expected-announcement table match the live studio's role and name.
- **SC-002**: 0 scripts or checks are reported as performed without a record.
- **SC-003**: The limitations list has at least one entry per category (automated finding, platform, design).
- **SC-004**: The negative self-test catches each forbidden pattern class (performed without record, missing field, compliance claim, empty limitations).

## Assumptions

- The owner runs the walkthrough on their own Windows 11 machine with Narrator; the Windows build is recorded.
- The studio's in-app High contrast theme (MG-403/MG-533) and Windows contrast themes are both in scope; the studio does not yet switch automatically with the Windows contrast theme (listed as a limitation unless implemented).
