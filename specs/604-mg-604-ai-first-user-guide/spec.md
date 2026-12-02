# Feature Specification: MG-604 AI-first user guide

**Feature Branch**: `604-mg-604-ai-first-user-guide`

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-604 AI-first user guide: Rewrite the quickstart and user guide around the AI-first flow (open the app, Compose with AI, accept, paste a Claude key or use the detected local model, write a brief, review the plan, generate, approve, edit, review and export) with current native screenshots (only real captures; existing ones where they still match, otherwise marked pending until MG-609). No obsolete menu names; every step traced to a tested command; extend the round 3 guide checker or add a round4 equivalent. Update rather than duplicate."

**Dependency and divergence**: Predecessor MG-603 (guided tour, done in this worktree). MG-596/597 (Studio pages,
Panels tab) were not merged into main when this guide was written; the guide describes the studio as merged at that
time (MG-585..595, MG-598..603), names only commands that exist in the live keyboard map, and says where the layout
will change (Panels tab, Review page) without claiming keys that do not exist yet. When MG-596/597 land, the checker
fails on any command the guide names that is renamed, which forces the update. Screenshots: the MG-609 native
re-capture is later; until then existing native captures are used only where they still show what the step describes,
and every other screen is marked "Screenshot pending (MG-609)".

## Clarifications

### Session 2026-12-02

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker.

- Q: How does the checker recognise the eleven flow steps? → A: `### Step N: <name>` headings, N = 1..11, in order; each name must contain its keyword (open, Compose with AI, accept, connect, brief, plan, generate, approve, edit, review, export, case-insensitive). Any other `### ` section is allowed between them (for example the offline path).
- Q: What counts as "obsolete"? → A: the retired catalogue routes (items with home `retire`: **View > Panels**, the duplicate "Return to start") plus a short list in the checker with a reason each (the old first-run step **View > Composer workbench** for reviewing a proposal). An obsolete path is reported even when it still exists in the keyboard map.
- Q: Which captures may be reused? → A: existing native captures (native-*.png under the approved MG-302 folders) only where the screen still shows what the step describes (the Compose "Create a song" page, the Edit page, the guided export dialog). Start screen, connect dialog, Compose with AI steps, plan card and approvals get "Screenshot pending (MG-609)".
- Q: Does the guide name the Panels tab and Review page keys before MG-596/597 land? → A: No keys: it names them as coming with the layout redesign and points to today's commands (View > Workspaces > Analyze, the AI composer Approvals tab). The checker would fail on a non-existent command, so nothing untested is claimed.
- Q: Is a new CTest test registered or the round 3 entry extended? → A: Both under the same script: `round3_guides_check.py --feature MG-604` (new GUIDES entry with sections menus, keys, tests, trace, shots, links, flow, obsolete), CTest `docs.round4_guide_mg604`; the existing `docs.round3_guide_mg573` keeps checking the same file with its own sections.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A newcomer makes a first song with AI by following the guide (Priority: P1)

A person who has never used the studio opens the quickstart and follows it from start to finish: open the app, choose
Compose with AI on the start screen, agree to connect, paste a Claude key (or use a local model that the studio found),
write a brief, review the AI's plan, generate, approve the changes, edit a few notes, review and export MIDI files.
Each step says what to press, what they will see and what is kept or sent.

**Why this priority**: The owner's Round 4 mission: AI composition first, with a visible offline path.

**Independent Test**: The checker finds the eleven flow steps in order, each with at least one registered test cited.

**Acceptance Scenarios**:

1. **Given** the quickstart, **When** the checker reads it, **Then** it finds the eleven flow steps as numbered sections in the required order.
2. **Given** any step, **When** the checker reads it, **Then** every menu path in it exists in the live keyboard map and every key written after a path equals that command's key.
3. **Given** any step, **When** the checker reads it, **Then** it cites at least one registered CTest test that exercises the step.

---

### User Story 2 - The offline path stays visible (Priority: P1)

A person who does not want AI, or whose connection fails, finds in the same guide how to compose offline and what the
studio announces when it falls back. Nothing in the guide suggests that anything connects before they agree.

**Why this priority**: Owner decision: offline equally reachable; fallback always announced; no connection before acceptance.

**Independent Test**: The checker requires an offline section and the consent wording ("nothing connects" before acceptance).

**Acceptance Scenarios**:

1. **Given** the guide, **When** read, **Then** a section explains Compose offline and the announced fallback, with tests cited.

---

### User Story 3 - No obsolete names, no fake pictures (Priority: P1)

The guide never names a retired command (for example **View > Panels** or the old "View > Composer workbench" first
step) and every picture is a real native capture or an explicit "Screenshot pending (MG-609)" marker.

**Why this priority**: Plan acceptance: no obsolete menu names; current native screenshots only.

**Independent Test**: Seeded negative cases (retired path, unknown path, wrong key, unregistered test, missing step,
step out of order, drawn picture) each fail the checker.

**Acceptance Scenarios**:

1. **Given** a guide that names a retired command from the catalogue, **When** checked, **Then** it fails with an `obsolete` defect.
2. **Given** an image that is not an existing native capture, **When** checked, **Then** it fails; a pending marker is counted and reported.

---

### User Story 4 - The longer guides point to the quickstart instead of repeating it (Priority: P2)

The AI composer guide (MG-575) starts by pointing to the AI-first quickstart for the first song and keeps its
in-depth material; the professional guide's references to the first steps point to the quickstart.

**Why this priority**: "Update rather than duplicate".

**Independent Test**: The AI composer guide links to the quickstart's flow section.

### Edge Cases

- No key and no local model: the guide says what the studio shows (connection state words, announced fallback) and how to continue offline.
- Key rejected: the guide says the key is not stored and how to retry.
- A step whose screen has no matching native capture: marked pending, never drawn.
- The guided tour: mentioned as optional (Help > Guided tour...), never required.
- Real Claude use costs money on the person's key: said plainly before the key step.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: docs/guides/quickstart.md MUST be rewritten around the AI-first flow with eleven numbered step sections in this order: open the app; Compose with AI; accept; connect (Claude key or detected local model); write a brief; review the plan; generate; approve; edit; review; export.
- **FR-002**: Every menu path MUST exist in the live keyboard map (docs/round3/ux/keyboard.md, checked against the live window by `test_keyboard_action_map`); every key written after a path MUST equal its default key.
- **FR-003**: Every step section MUST cite at least one registered CTest test; every cited test MUST be registered.
- **FR-004**: The guide MUST NOT name a retired command (catalogue items whose home is `retire`) or a known obsolete first-run path (list kept in the checker with the reason).
- **FR-005**: Every image MUST be an existing native capture (native-*.png in the approved capture folders); screens without a matching capture MUST carry "Screenshot pending (MG-609)".
- **FR-006**: The guide MUST contain an offline section (Compose offline, announced fallback) and state that nothing connects before the person agrees, and that Claude use is billed to their key.
- **FR-007**: The round 3 guide checker MUST gain a `MG-604` entry with the new `flow` and `obsolete` sections, registered as CTest `docs.round4_guide_mg604`; the negative self-test MUST cover the new defect classes.
- **FR-008**: The existing `docs.round3_guide_mg573` check on the same file MUST keep passing (same file, same rules).
- **FR-009**: The AI composer guide MUST point to the quickstart flow for the first song rather than repeating it.

### Non-goals

- New screenshots (MG-609); describing MG-596/597 layout before it exists; usability claims.

### Key Entities

- **Flow step**: heading number, name, cited tests, commands named.
- **Obsolete name**: retired catalogue route or listed obsolete path with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 11 of 11 flow steps present in order, each citing at least one registered test.
- **SC-002**: 0 unknown or obsolete menu names; 0 key mismatches.
- **SC-003**: 0 non-native images; every pending screen counted.
- **SC-004**: every new defect class detected by the negative self-test.

## Assumptions

- "User guide" for the AI-first flow is the quickstart itself (one place); the AI composer guide is the in-depth companion.
- The keyboard map (docs/round3/ux/keyboard.md) is the authority for current command names because a live-window test keeps it equal to the studio.
