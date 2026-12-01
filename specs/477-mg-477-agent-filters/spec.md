# Feature Specification: MG-477 Agent filters

**Feature Branch**: `477-mg-477-agent-filters`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-477 Agent filters: Filter by role, section, track, status and provider. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Keyboard accessible, counts reflect actual visible records. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-476 (sequencing predecessor; MG-467..476 are developed in parallel by
other agents and are not required by this feature). The durable song sessions (MG-359) already hold every agent task
of the song: its role (one of the 20 role profiles), its region (the whole song or one section's bars), its current
assignment (MG-360: tracks of the scope, provider profile), and its lifecycle state (MG-357). With many sessions and up
to hundreds of tasks the musician needs to narrow what is shown. This feature adds agent filters: five facets (role,
section, track, status, provider) over the durable task records, with a count next to every choice and a summary of how
many tasks are shown out of how many exist. Filtering is a view: it reads durable records and writes, sends, starts or
changes nothing. The task records stay owned by the session service; the filter selection is view state only.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which sessions' tasks are included? → A: Every session of the workspace, whatever its status (active, paused, interrupted, completed, cancelled), so history stays visible; closed sessions are not hidden by default (the status facet narrows tasks).
- Q: Is the filter selection persisted? → A: No. It is view state of the open panel; reopening shows all tasks. Nothing is written to the song or to per-user settings.
- Q: How is a facet count defined when the facet itself has a selection? → A: Count = number of records visible if that facet's selection were exactly that one value and the other facets kept theirs (so a count is what choosing that value alone shows).
- Q: Does a whole-song task match a section choice, and an all-tracks task match a track choice? → A: No; they have their own values "Whole song" and "All tracks" (exact match), so counts add up and nothing is shown twice under assumed scopes.
- Q: When are records re-read? → A: On panel creation and on Refresh (explicit); the filter is re-applied to the new records and selections are kept.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Narrow the agent work to what matters now (Priority: P1)

The musician has a song with two sessions. They choose the role "Bass specialist" and the status "Waiting for
approval" and see exactly those tasks, with "Showing 2 of 34 tasks" and the remaining choices showing how many tasks
each would show.

**Why this priority**: Core of the feature - filter by role, section, track, status and provider.

**Independent Test**: For a seeded set of sessions, every combination tested returns exactly the records a brute-force
oracle (OR within a facet, AND across facets) returns, in queue order.

**Acceptance Scenarios**:

1. **Given** no filter, **Then** every task of every readable session is shown and the summary says "Showing N of N tasks".
2. **Given** roles {bass_specialist, rhythm_specialist}, **Then** tasks of either role are shown (OR within a facet).
3. **Given** role bass_specialist and section "verse", **Then** only bass tasks of the verse region are shown (AND across facets).
4. **Given** a filter with no match, **Then** the list is empty, the summary says "Showing 0 of N tasks" and says how to clear the filters.

---

### User Story 2 - Counts that match what is shown (Priority: P1)

Next to each choice the musician sees a number. Choosing it shows exactly that many tasks (when it is the only change).
The summary count always equals the number of rows listed.

**Why this priority**: Acceptance - counts reflect actual visible records.

**Independent Test**: For every facet value under several filters, the displayed count equals the number of records
visible if that facet's selection were exactly that value with the other facets unchanged; the summary's visible count
equals the list row count in the panel.

**Acceptance Scenarios**:

1. **Given** role filter bass_specialist, **Then** the count next to status "queued" equals the number of queued bass tasks.
2. **Given** a value with no matching task under the other filters, **Then** its count is 0 and it is still listed.

---

### User Story 3 - Operate everything from the keyboard, without colour (Priority: P1)

The musician moves between the five facet lists with Tab, toggles a choice with Space, clears all filters with a
shortcut, and reads every row and choice as text (role title, region, tracks, state in words, provider in words).

**Why this priority**: Acceptance - keyboard accessible.

**Independent Test**: An offscreen panel test toggles choices with Space only, clears with the shortcut, and checks
accessible names of every control and that no state is expressed only by colour.

**Acceptance Scenarios**:

1. **Given** the focus on the role list, **When** Space is pressed on "Bass specialist (5)", **Then** the list shows 5 rows and the summary is updated.
2. **When** the clear shortcut is pressed, **Then** every facet is cleared and all tasks are shown.

---

### User Story 4 - Provider choices stay truthful (Priority: P2)

Tasks assigned to a provider profile that is not configured on this computer are listed under that profile, named as
"not configured on this computer", never under another provider.

**Independent Test**: A task assigned to an unknown pp_ id is counted under that id with the not-configured label.

### Edge Cases

- A session that cannot be read (damaged records) is skipped and named in a note; its tasks are not counted in M.
- No sessions: the summary says there are no agent tasks yet; facets are empty.
- A task scope with no explicit tracks covers every track: it is listed under the track choice "All tracks" (exact
  match, not expanded to each track name).
- A whole-song task is listed under the section choice "Whole song", not under every section.
- A selected value that no longer exists after a refresh (for example, the only task of a profile was reassigned to
  another profile) stays selected with count 0 so the musician sees why nothing is shown.
- A read-only workspace (second instance) is filtered exactly the same way: nothing is written either way.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST build one agent record per durable task of every readable song session, with session,
  branch, plan key, role id and title, region (whole song or section label and bars), tracks (or all tracks), lifecycle
  state and provider profile id, from durable records only.
- **FR-002**: The system MUST filter records by role, section, track, status and provider: a record is visible when,
  for every facet with a selection, its value (any of its values, for tracks) is selected (OR within, AND across).
- **FR-003**: Each facet MUST list every value present in the records, plus selected values not present, each with the
  count of records that would be visible if that facet's selection were exactly that value and the other facets kept
  theirs.
- **FR-004**: The summary MUST state "Showing V of M tasks" where V is the number of visible records and M the number of
  records; the panel MUST list exactly V rows.
- **FR-005**: Visible records MUST keep a stable order: session creation order, then queue order.
- **FR-006**: Provider values MUST be named in words: "Offline (native algorithms)", the configured profile's label
  and model, or "profile <id> (not configured on this computer)"; a profile is never substituted or merged.
- **FR-007**: Filtering MUST NOT write any record, send any request or start, move or retry any task.
- **FR-008**: The panel MUST be fully operable by keyboard (Tab between facet lists and the result list, Space to
  toggle a choice, an explicit clear shortcut, Refresh shortcut) with accessible names on every control and text for
  every state.
- **FR-009**: Unreadable sessions MUST be reported in notes and excluded from counts.
- **FR-010**: Records MUST include tasks of every session status; records are re-read only on creation and explicit
  Refresh, keeping the current selections (selected values that vanished stay listed with count 0).

### Non-functional Requirements

- **NFR-001**: Filtering 512 records (the plan task limit) with five active facets MUST complete in under 50 ms on the
  reference build (measured by the check, reported, not invented).
- **NFR-002**: The filter model MUST be part of the Qt-free core (no Qt, no network).

### Non-goals

- Saving filter selections in the song or per user (view state only in this feature).
- Free-text search, sorting choices and task actions (task actions are MG-478 and the cards of MG-468).

### Key Entities

- **Agent record**: read-only projection of one durable task (session, task, key, role, region, tracks, state, provider).
- **Agent filter**: the selected values per facet (view state).
- **Facet count**: value, label, count, selected.

## Success Criteria *(mandatory)*

- **SC-001**: For every tested filter, visible records equal the brute-force oracle exactly (0 differences).
- **SC-002**: For every facet value under every tested filter, the shown count equals the oracle count (0 differences).
- **SC-003**: The summary visible count equals the panel's row count in 100% of panel checks.
- **SC-004**: Every filter action in the panel test is performed with the keyboard only; zero controls without an accessible name.
- **SC-005**: Zero new workspace events, attempts or task transitions after any number of filter changes.

## Assumptions

- Agent tasks are the MG-359 durable tasks; roles without tasks are not listed (the role catalog is MG-467).
- Status values are the nine MG-357 lifecycle states named in words.
- The panel is undocked (like MG-454..456) until the shell hosts it; MG-481 integrates the visualization panels.
