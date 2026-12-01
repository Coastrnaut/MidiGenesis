# Feature Specification: MG-399 Dock consolidation

**Feature Branch**: `worktree-agent-ade5b958be22aaf8b` (spec directory `399-mg-399-dock-consolidation`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-399 Dock consolidation: Merge overlapping Models/Provider Studio, Composer session/workbench and legacy panels. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Preserve capabilities, commands and advanced diagnostics without duplicate paths. Preserve existing functionality and approved Round 3 decisions."

**Context**: The studio has two provider docks (Models, MG-117/172; Provider studio, MG-292) whose controls overlap -
the MG-309 capability map lists 7 Models controls as duplicates of Provider studio controls - and two composer docks
(Composer session, MG-221/330; Composer workbench, MG-293/329) that both run and review AI composition work. The
Studio 2.0 shell (`--shell=studio2`) shows these as four separate panels. The classic studio must stay unchanged until
the shell reaches parity (AutoCreator section 7).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: What counts as proof that a hidden Models control is a true duplicate? → A: A Qt test that changes the kept Provider studio control and the hidden Models control in two fresh windows and compares the persisted per-user setting (or the shared in-memory object, e.g. the same account pool) - identical results only. Pairs that write different settings (for example per-request output tokens vs the session token limit) are kept and relabelled.
- Q: Is the widget moved, or wrapped? → A: Moved: the merged dock's tab holds the same widget object (QDockWidget::widget), and the old dock keeps a short placeholder label naming the new place, so object names, signal connections and tests that look widgets up by name keep working.
- Q: Does the merge apply when the shell is classic? → A: No. Only `--shell=studio2` builds the merged docks; the classic window is untouched.
- Q: What happens to the Jobs dock and other legacy panels? → A: Out of scope here; job summaries move into MG-400 progress and notifications. This feature merges only the two named overlapping pairs.
- Q: Are layout settings migrated? → A: No migration: the studio2 layout version changes, so saved studio2 arrangements fall back to the new defaults (view preference, never song data); classic layouts are unaffected.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One place for providers (Priority: P1)

In the Studio 2.0 shell the musician opens one "AI providers" panel with tabs for setup (models, endpoints, keys,
accounts, local servers, network mode) and for the provider studio (mode, consent, status check, cost and budgets,
transcripts, payload diagnostics). A setting that exists in both old panels appears once.

**Why this priority**: The duplicated provider controls are the main confusion named in the capability map.

**Independent Test**: In studio2, every capability-map object of the Models and Provider studio docks is reachable in
the merged panel or recorded as a verified duplicate whose remaining twin changes the same stored setting; the old
View > Panels commands open the matching tab.

**Acceptance Scenarios**:

1. **Given** the studio2 shell, **When** View > Panels > Models or View > Panels > Provider studio is chosen, **Then**
   the AI providers panel opens on the matching tab with keyboard focus inside it.
2. **Given** a duplicated control pair, **When** its kept control is changed, **Then** the stored setting the hidden
   twin wrote changes identically (parity test), so nothing is lost by hiding the twin.
3. **Given** a control pair that only looks alike (different settings), **When** the panel is shown, **Then** both stay
   visible with distinct labels; nothing is hidden.

---

### User Story 2 - One place for AI composer work (Priority: P1)

In the Studio 2.0 shell the musician opens one "AI composer" panel with tabs Session (guided/collaborative session,
roles, progress) and Workbench (plan, proposals, compare, approve). The old commands open the matching tab.

**Independent Test**: The panel holds the existing session and workbench widgets (same objects, no copy of their
state); approve, compare and session commands work as before through the same document path.

---

### User Story 3 - Diagnostics and classic stay intact (Priority: P2)

Advanced diagnostics (payload inspector, status check, account notices, transcripts, keyboard paths) stay reachable
from the merged panels; the classic window keeps its 16 docks, objects and tests unchanged.

### Edge Cases

- A saved studio2 layout from before this feature names the old docks: they stay hidden; the merged docks follow the
  workspace default (layout version bump discards stale saved arrangements, as MG-395 defines).
- The Library dock is missing (no database): unaffected.
- Focus traversal (F6) and keyboard map: the merged docks are regions; the old docks are never visible in studio2.
- A command that targets a hidden old dock (showPanel by object name) is redirected to the merged dock and tab.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In studio2 the shell MUST show one dock `dockProviders` ("AI providers") with tabs "Setup" (the Models
  panel widget) and "Provider studio" (the Provider studio widget), and one dock `dockComposer` ("AI composer") with
  tabs "Session" and "Workbench" (the existing widgets, moved, not copied).
- **FR-002**: The old docks (dockModels, dockProviderStudio, dockComposerSession, dockComposerWorkbench) MUST stay as
  objects but never be shown in studio2; View > Panels commands and any showPanel request for them MUST open the
  merged dock on the matching tab.
- **FR-003**: A Models control MUST be hidden in the merged Setup tab only when an automated parity test shows that its
  Provider studio twin changes the same stored state; controls with different meaning MUST stay with distinct labels.
- **FR-004**: Every command id (actionShowModels, actionShowProviderStudio, actionShowComposerSession,
  actionComposerWorkbench) and every keyboard binding MUST keep working in both shells.
- **FR-005**: The studio2 layout catalog MUST list the merged docks instead of the four old docks; every Professional
  layout union still covers the whole catalog; the layout version changes.
- **FR-006**: The classic window MUST be unchanged (16 docks, same object tree, all existing tests green).
- **FR-007**: A Qt-free consolidation table MUST record, for each old dock, its merged dock and tab, and for each
  duplicate pair whether it is hidden (with the parity test name) or kept (with the reason).
- **FR-008**: Opening the merged panels MUST NOT contact a provider or create a network object.
- **FR-009**: Consent, budget and payload-review behaviour MUST be unchanged by the move (same dialogs and gates);
  the merged docks, tabs and placeholders MUST have spoken names and be reachable by keyboard.

### Non-Goals

- Merging Tracks with Track manager or Chords with Harmony lane (later parity work); removing any classic dock.

### Key Entities

- **Consolidation entry**: old dock, merged dock, tab, command id.
- **Duplicate pair**: kept object, hidden object, decision (hidden / kept), parity test or reason.

### Data ownership

Settings stay in their existing per-user stores (provider settings, studio preferences, credential manager); sessions
and proposals stay in the workspace/document. The merge moves widgets only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of capability-map objects of the four old docks are reachable in studio2 (visible in a merged tab,
  or hidden with a passing parity test).
- **SC-002**: 4 of 4 old View > Panels commands open the matching merged tab with focus inside it.
- **SC-003**: Visible duplicate provider paths in studio2 drop from 7 to 0: 4 parity-proven twins hidden; the 3
  look-alike pairs that differ in meaning stay visible with distinct labels and a recorded reason.
- **SC-004**: All classic tests (keyboard map, focus traversal, accessible naming, provider studio, composer workbench,
  composer session) pass unchanged; no network object is created.

## Assumptions

- Moving a widget between docks keeps its signal connections and state (Qt reparenting).
- The workbench/session duplication is a layout duplication (two docks), not a state duplication: both already read
  the same document and service (MG-329/330).
