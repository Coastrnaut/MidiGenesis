# Feature Specification: MG-311 Wireframes

**Feature Branch**: `worktree-agent-ac0778c3a71955abc` (spec directory `311-mg-311-wireframes`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-311 Wireframes: Create responsive wireframes for the five workspaces (Compose, Edit, Arrange, Analyze, History), first-run and recovery, at 1280x720 and 1920x1080, as hand-authored original SVG clearly labelled "conceptual wireframe — not built UI", with annotated interactions. Define prioritized user journeys, requirements, non-goals, error states and acceptance: Annotated interactions at 1280x720 and 1920x1080; not claimed as built UI. Checker validates SVG dimensions, labels and annotation coverage."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: How are 14 SVGs authored without drifting apart? → A: Each screen is written by hand as an original layout specification (regions, controls, callouts, annotation text) in `docs/round3/ux/wireframes/screens.json`; a small committed script `scripts/ux_wireframes.py render` draws both sizes from it with the documented responsive rules. "Hand-authored" means original content written for this project (no tool export, screenshot, template or third-party artwork). The checker fails if a committed SVG differs from a fresh render (no silent drift).
- Q: Where do annotation texts live? → A: Inside each SVG as a visible numbered legend (`<g id="annotations">`, one `<text data-n="N" data-capability="...">` per entry) and in the companion document `docs/round3/ux/wireframes.md` table generated from the same JSON; callouts are `<g class="callout" data-n="N">`.
- Q: What responsive rule distinguishes the sizes? → A: 1920x1080 shows left, right and bottom regions open; 1280x720 keeps the right region at 320 px, collapses the bottom region into a tab strip and moves secondary right panels into tabs; header and transport always visible. Callouts on collapsed elements point at the tab that reveals them.
- Q: What minimum annotation keywords apply? → A: recovery: "nothing is sent", "new revision", "retry", "discard"; first-run: "offline", "consent"; every workspace: one annotation on the save state and one on the transport.
- Q: Minimum font size and colours? → A: 12 px minimum; neutral greys only; status shown with text and shape. Accessibility is a design target, not a conformance claim.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See each workspace before it is built (Priority: P1)

The owner and later implementers look at a wireframe of each workspace (Compose, Edit, Arrange, Analyze, History)
and understand where the header, transport, panels and key controls go, at a laptop size (1280x720) and a desktop
size (1920x1080).

**Why this priority**: The wireframes turn the MG-309 information architecture into a concrete layout that later
GUI features implement and test against.

**Independent Test**: the wireframe checker finds 14 SVG files (7 screens x 2 sizes), each with exact dimensions,
the "Conceptual wireframe — not built UI" label (visible and in the title), the global header elements and at least
five numbered annotations.

**Acceptance Scenarios**:

1. **Given** the wireframe set, **When** the checker runs, **Then** every screen exists at both sizes with width, height and viewBox equal to the size.
2. **Given** a wireframe without the conceptual label, **When** the checker runs, **Then** it fails.
3. **Given** a numbered callout without an annotation text (or the reverse), **When** the checker runs, **Then** it fails.

---

### User Story 2 - First run and recovery are designed, not improvised (Priority: P1)

A new user sees a first-run screen (choose AI-first or Professional, start a song offline, optional provider setup
that sends nothing). A returning user after a crash sees a recovery screen that shows the last saved revision,
interrupted and uncertain tasks, and safe choices (inspect, resume, restore as new, export) with no destructive
default and no automatic network request.

**Independent Test**: the first-run and recovery wireframes exist at both sizes and their annotations mention the
required safe behaviours (checker looks for required annotation keywords per screen).

---

### User Story 3 - Annotations link to real capabilities (Priority: P2)

Each annotation names what the user does (click, key, drag), what happens, and which existing capability (MG-309
capability-map object) or new Studio 2.0 element it refers to.

**Independent Test**: every annotation carries a capability reference that exists in the capability map or is
marked as new; each workspace's annotations cover its default panels from the IA.

### Edge Cases

- At 1280x720 not every panel fits: the wireframe shows which panels collapse into tabs, and the annotation says how to reach them.
- Text in wireframes must stay readable: minimum 12 px font size.
- Colours in wireframes are neutral greys; any status uses text and shape as well (no colour-only meaning).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Seven screens (compose, edit, arrange, analyze, history, first-run, recovery) MUST each exist at 1280x720 and 1920x1080 as original SVG files under docs/round3/ux/wireframes/.
- **FR-002**: Every SVG MUST state "Conceptual wireframe — not built UI" in its title element and as visible text.
- **FR-003**: Every SVG MUST show the global header elements from MG-309 (song and version, revision, save state, draft or accepted, task status, transport, tempo/key/meter); the first-run screen MAY show a reduced header but MUST show the save state.
- **FR-004**: Every SVG MUST contain at least five numbered callouts, each matched by exactly one annotation with action, result and capability reference.
- **FR-005**: Annotation capability references MUST be objects in the MG-309 capability map or explicitly marked `new:<name>`.
- **FR-006**: The 1280 and 1920 variants MUST differ in layout where space requires (documented responsive rule), not just scale.
- **FR-007**: Recovery annotations MUST include: nothing is sent automatically, restore as a new revision, uncertain task choice (retry or discard); first-run annotations MUST include offline by default and consent before any request.
- **FR-008**: A companion document MUST list every screen, the responsive rules and the annotation table; a checker with a negative self-test MUST validate FR-001..FR-007.
- **FR-009**: No screenshot of a built UI and no third-party artwork is used; all shapes are original.
- **FR-010**: Each workspace wireframe MUST annotate at least one keyboard route (workspace shortcut, level switch or command search).
- **FR-011**: The header on every workspace wireframe MUST show draft or accepted state as text with a shape marker.
- **FR-012**: The recovery wireframe MUST include a banner that says what is safe, what is not saved and what to do.

### Key Entities

- **Screen**: id, title, size variants, regions, callouts.
- **Annotation**: number, action, result, capability reference.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 14 of 14 SVGs pass dimension, label and header checks.
- **SC-002**: 100% of callouts matched to annotations; 100% of capability references resolve.
- **SC-003**: Negative self-test detects 100% of seeded defect classes.

## Assumptions

- Wireframes are conceptual; they are not evidence of usability and not screenshots (constitution VI).
- Wireframe text uses the MG-310 glossary labels; the MG-310 checker scans quoted labels in the companion document.
- Divergence: MG-303 task flows run concurrently; annotations reference MG-309 journeys and should be cross-checked with MG-303 when merged.
