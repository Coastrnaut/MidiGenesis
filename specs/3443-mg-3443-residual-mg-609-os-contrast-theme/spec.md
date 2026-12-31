# Feature Specification: MG-3443 Observed Windows contrast theme kept apart from the screenshot run's own themes

**Feature Branch**: `feat/spec-ahead-10` (spec directory `3443-mg-3443-residual-mg-609-os-contrast-theme`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3443 (residual on MG-609, full review NA-0602 'capture the screenshot run under a Windows contrast theme too'): AC-1 Internal theme list is distinct from observed Windows contrast theme, covered by a test assertion that fails when the behaviour is planted out."

## Reading of the ledger text (smallest testable reading)

The MG-609 native screenshot run captures pages in the studio's own three themes (light, dark, high-contrast), applied
by the studio itself. The run record already notes the system colour scheme (light or dark) and whether the run used a
remote session, but nothing records whether Windows itself had a contrast theme on. A screenshot labelled
"high-contrast" therefore cannot be told apart from a run made under a Windows contrast theme, and a future run made
under a Windows contrast theme (the NA-0602 ask) would not say so.

This feature records the observed Windows contrast state of each run as its own field, keeps the studio's own theme
list as a separate fixed field, and makes the manifest check refuse a manifest where the two are mixed or the observed
state is malformed. Running the capture under a Windows contrast theme is an owner step (it changes a system setting
and shows windows on the owner's screen); this feature makes such a run recognisable, it does not perform it.

## What is already on main

- The capture tool (`tests/tools/screenshot_inventory.cpp`) applies the three studio themes and writes the run record
  with `system_color_scheme` and `remote_session` (lines 1254-1268); each shot records its studio `theme`.
- The manifest builder and check (`mg_repo_check screenshot-inventory`, tools/repo_check/checks/screenshot_inventory.cpp)
  copy those run fields and refuse a shot whose theme is not one of the three; tests `governance.screenshot_inventory`
  and `governance.screenshot_inventory_selftest`.
- The studio reads the Windows contrast state for its "System" theme (`src/gui/mainwindow.cpp` lines 1360-1368).

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: Where does the observed state come from on Windows? → A: The same system query the studio's "System" theme uses: contrast on or off, and the scheme name Windows reports with it (none when it reports none); the reading source is named in the field.
- Q: Which manifests get the two fields? → A: Every manifest the builder writes from a capture record, MG-302 and MG-609 alike; a capture record without the observed state (made before this feature) gives "not observed" with the reason "not recorded by this capture".
- Q: Does the README the builder writes for MG-609 mention the new field? → A: Yes, one line: shot themes are the studio's own; the Windows contrast state of the run is recorded separately.

### Session 2026-12-31

- Research's four sentences of 2026-12-25 (ledger notes, outside read) are in FR-001, FR-004 and SC-001.
- Q: Which names are Windows' own? → A: High Contrast Black, High Contrast White, High Contrast #1 and #2 (Windows 10 and 11), Aquatic, Desert, Dusk and Night sky (Windows 11), and the names of their theme files hcblack, hcwhite, hc1 and hc2. Letter case does not count; the name is written as Windows gives it. Any other name could be a person's own and becomes "custom" (default, can be undone).
- Q: How are the reading rules tested without changing Windows? → A: The dry run asks them with fixed readings and reports a wrong answer as a tool error, which the plan check refuses (ux.screenshot_inventory_plan). A plan with the fields is checked like a manifest.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reviewer tells studio themes from the Windows contrast theme (Priority: P1)

A reviewer opens a screenshot manifest and sees two separate things: the list of studio themes the run applied, and
the Windows contrast state observed during the run (on or off, the scheme name when Windows gives one, and where the
reading came from). A shot's theme is only ever a studio theme.

**Why this priority**: AC-1, the whole feature.

**Independent Test**: the manifest check's self-test builds synthetic manifests and requires each planted mix-up to be
refused; with the new rules removed, the planted cases are missed and the test fails.

**Acceptance Scenarios**:

1. **Given** a capture run, **Then** its record and manifest carry the studio theme list (exactly light, dark, high-contrast) and, separately, the observed Windows contrast state.
2. **Given** a manifest whose studio theme list gains a Windows contrast entry, **Then** the check refuses it naming the field.
3. **Given** a manifest whose observed contrast state is malformed (on/off not a yes/no value, an unknown reading source), **Then** the check refuses it.
4. **Given** a manifest that has one of the two fields but not the other, **Then** the check refuses it.
5. **Given** a manifest recorded before this feature (neither field), **Then** it stays valid unchanged.

### Edge Cases

- Off Windows, or when the reading fails, the observed state says "not observed" with the reason; it never guesses "off".
- A run under a Windows contrast theme still applies the studio's three themes; the manifest says both, so a reviewer sees the studio themes were captured under a Windows contrast theme.
- The planning dry run (offscreen) records "not observed" with the reason "offscreen dry run".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every capture record and every manifest built from it (MG-302 and MG-609) MUST carry the studio theme list and, as a separate field, the observed Windows contrast state (observed yes/no, on yes/no, scheme name or none, reading source, reason when not observed). The state is read before the first and after the last shot. When the two differ, observed is no, with the reason "the Windows contrast state changed during the run". The scheme is written only when contrast is on. A name that is not one of Windows' own is written as "custom".
- **FR-002**: The manifest check MUST refuse a studio theme list other than exactly light, dark and high-contrast, a malformed observed state, or a manifest with only one of the two fields. Malformed means: not an object; observed not yes/no; source not one of the two names; when observed, on not yes/no or scheme neither a name nor none; when not observed, on or scheme not empty or the reason missing.
- **FR-003**: A manifest without either field (recorded before this feature) MUST stay valid; no recorded manifest, PNG or README changes.
- **FR-004**: The self-test MUST plant each refusal of FR-002 and fail when any is missed. The self-test's capture record has contrast on and the scheme "High Contrast Black"; the built manifest must hold exactly these values. A second capture without the field must give "not recorded by this capture". Planted faults: a builder that drops the captured value, and one that writes neither field.
- **FR-005**: The capture tool MUST only read the Windows contrast state, never change it.

### Key Entities

- **Studio theme list**: the three themes the run applies.
- **Observed contrast state**: observed (yes/no); on (yes/no when observed, empty otherwise); scheme (a name or none when observed, empty otherwise); source (the system query, or unavailable); reason (required when not observed).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The self-test detects all three new planted mix-ups (scenarios 2-4) and still detects every earlier defect (backlog.mg_3443.ac01). backlog.mg_3443.ac01 passes only when the output names all three planted mix-ups as detected.
- **SC-002**: With the new check rules removed, backlog.mg_3443.ac01 fails (the ledger's planted-out case).
- **SC-003**: The current check of the recorded manifests (`governance.screenshot_inventory`) passes unchanged.

## Assumptions

- The capture itself is run later by the lead with the owner's agreement; a run under a Windows contrast theme needs the owner to switch that theme on.
- No CHART input, metric or registry row is involved; stored projects and songs are not touched.
- Windows is the only platform for native captures; other hosts record "not observed".

## Notes

- No split; about 1.5 h.
