# Feature Specification: MG-442 Arrangement templates

**Feature Branch**: `442-mg-442-arrangement-templates`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-442 Arrangement templates: Browse existing template catalog with preview and adaptation. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Selection generates draft alternative; no overwrite. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: This feature depends on MG-441 (arrangement module MG-437..MG-441). The catalog is the
existing arrangement template catalog (MG-251, historical MG-060 forms plus the newer templates); it is read, never
changed. The open song is owned by the song workspace (attached mode) or the studio document (legacy mode). Choosing a
template never changes the open song: it produces a separate draft alternative. In a workspace the alternative is one
new version on a new alternative branch, made by the person, so the main branch head stays exactly as it was. Without a
workspace the alternative is saved only as a new song file the person chooses, and an existing file - including the
open song's own file - is never overwritten.

## Clarifications

### Session 2026-11-30

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which song material belongs to a source section, and how is it placed? → A: Ownership by onset bar, as in MG-437: a note, controller event or chord belongs to the section whose bars contain its start. Placement repeats the source bars from the target section's first bar (repetition r starts r x source-bars later) and stops at the target section's end; a placed note or chord that would cross the target section's end is shortened to it. Material outside every song section is not placed (a notice counts it), except program changes at tick 0, which stay at tick 0 as track setup.
- Q: What happens to locks in the alternative? → A: Locks fail closed, with the same rule the workspace applies to every version (the lock summary must stay equal and locked material unchanged): tracks keep their lock flags, the first placement of a note or chord keeps its lock flag and further copies are unlocked, and the preview lists every lock the alternative would break (locked track whose notes change, locked note or chord that moves or disappears, locked section replaced by the template). Creation is refused (`template.locked`) while that list is not empty; the person unlocks first or chooses another template. The original song's locks are untouched because nothing is written to it.
- Q: How is "the song changed since the preview" detected? → A: The preview records the song fingerprint (and, in a workspace, the revision token it was computed against); creation recomputes both and refuses on any difference (`template.stale_preview` / the service's stale refusal).
- Q: How are alternative branches named? → A: "template/<template id>-<base sequence>", with "-2", "-3", ... appended when the name exists; kind Alternative, created and committed by the person (kind manual edit, reason "Arrangement template <id>").
- Q: How does the key follow the material? → A: Key changes inside a source section are placed with the material (first repetition only); in addition, when the key in force at a source section's start differs from the key in force at the target position, a key change is added at the target section's first bar, so every placed bar sounds in its original key.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Browse the template catalog (Priority: P1)

The musician opens the arrangement templates panel and sees every template in the existing catalog with its name,
family, metre, nominal tempo, number of sections, total bars and nominal length. They narrow the list by typing (name,
id, alias or family) or choosing a family, and select a template to see its sections in order: label, type, bars,
energy target and which instrument roles play.

**Why this priority**: The musician cannot choose a form they cannot see; browsing is useful on its own.

**Independent Test**: The panel lists exactly the catalog entries in catalog order; filters return exactly the entries
whose id, name, alias or family contain the text (case-insensitive); the detail of a template equals its catalog data.

**Acceptance Scenarios**:

1. **Given** the panel is open, **Then** it lists every catalog template once, in catalog order, with its summary.
2. **Given** the filter text "pop", **Then** only templates whose id, name, alias or family contain "pop" (any case) are listed.
3. **Given** a selected template, **Then** its sections are shown in order with label, type, bars, energy and roles ("all roles" when unrestricted).

---

### User Story 2 - Preview how the template adapts the song (Priority: P1)

With a template selected, the musician sees how the current song would be re-arranged: for each template section,
which section of the song supplies its material (same section type first, otherwise the closest energy), how many bars
are repeated or cut, which tracks are silent there because the template does not give their role a part, the resulting
total bars and length at the song's tempo, and any notices (for example a metre difference, or locked material that the
alternative does not place). Nothing is written while previewing.

**Why this priority**: Preview before change (human control); the person decides with the consequences visible.

**Independent Test**: For fixture songs and several templates, the preview's mapping, bar counts and length equal hand
computed values, and the song is byte-identical before and after previewing.

**Acceptance Scenarios**:

1. **Given** a song with intro, verse, chorus and outro sections and a template with intro, verse, chorus, verse, chorus, outro, **Then** each template section names the song section of the same type as its source (repeated types cycle through the song's sections of that type in order).
2. **Given** a template section whose type the song lacks, **Then** the source is the song section with the closest energy target (earliest on ties), and the preview says so.
3. **Given** a template section longer than its source, **Then** the preview says the source repeats; shorter, the source is cut, with the bar counts.
4. **Given** a song with no sections, **Then** the whole song is treated as one source section and the preview says so.

---

### User Story 3 - Create a draft alternative without overwriting (Priority: P1)

The musician chooses "Create alternative". The adapted song is stored as a draft alternative next to the original: in a
workspace it becomes the head of a new alternative branch named after the template, and the main branch and the open
song are unchanged; without a workspace the musician chooses a new file name and the alternative is written there,
never over an existing file. The panel reports where the alternative is.

**Why this priority**: Acceptance - selection generates a draft alternative; no overwrite.

**Independent Test**: In a workspace, after creating an alternative the main branch head token and content are
identical to before, a new alternative branch exists whose head is a version by the person with the adapted song, and
creating a second alternative from the same template gets a distinct branch name. Without a workspace the open song,
its undo history and its file are unchanged, the new file holds the adapted song, and a target path that exists is
refused.

**Acceptance Scenarios**:

1. **Given** an attached workspace, **When** "Create alternative" is used, **Then** a new alternative branch "template/<id>-<n>" holds the adapted song as one version by the person, and the main head token is unchanged.
2. **Given** a read-only workspace (another instance holds the project), **Then** creation is refused with a clear message and nothing is stored.
3. **Given** legacy mode, **When** the musician picks a file name that already exists or equals the open song's file, **Then** creation is refused and nothing is written.
4. **Given** the song changed after the preview was shown, **When** "Create alternative" is used, **Then** it is refused as stale and the preview refreshes.

### Edge Cases

- Empty song (no notes, no sections): the alternative has the template's sections and no notes; the preview says there is no material.
- Song whose bars do not all have one length (several metres): adaptation is refused with a clear reason (the material cannot be placed bar for bar).
- Template metre differs from the song: the song's metre is kept; template bars count as song bars; a notice says so.
- Very long templates (up to the catalog's limits) and songs with 100,000 notes: preview and adaptation stay bounded (no quadratic blow-up) and complete.
- Locked tracks, sections, chords and notes: the preview lists every lock the alternative would break and creation is refused while any remain (fail closed); locks on the original are untouched.
- Unknown template id: refused, nothing stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The panel MUST list every template of the existing catalog in catalog order with id, name, family, metre, tempo, section count, total bars and nominal minutes; it MUST NOT change the catalog.
- **FR-002**: Filtering MUST keep exactly the templates whose id, name, any alias or family contains the filter text (case-insensitive), optionally restricted to one family.
- **FR-003**: The detail view MUST show the selected template's sections in order with label, type, bars, energy and roles.
- **FR-004**: Adaptation MUST be a pure function of the song and the template: each template section takes its material from a source section of the song (same type, cycling through occurrences; else closest energy, earliest on ties; whole song when the song has no sections), looping or cutting the source bars to the template section's length.
- **FR-005**: The adapted song MUST keep the song's tracks (same stable track ids, names, roles, channels, programs, lock flags), key, tempo at the start and metre; notes, controller events, chords and key changes are placed per FR-004; a track whose role a template section excludes is silent in that section (unless the person turns role filtering off).
- **FR-005a**: Ownership and placement MUST follow the onset-bar rule and repetition/cut rule in Clarifications; key changes MUST keep every placed bar in its original key; locks follow the material (Clarifications).
- **FR-006**: Note identities in the alternative MUST be unique: the first placement of a source note keeps its id, every further copy gets a new id; the song's id counter advances accordingly.
- **FR-007**: The preview MUST report the mapping, repeat/cut bar counts, silent tracks per section, total bars, minutes at the song tempo, and notices (metre difference, dropped tempo changes, material outside sections) and the locks the alternative would break; the song MUST NOT change.
- **FR-008**: In a workspace, "Create alternative" MUST store the adapted song as one version by the person on a new alternative branch forked at the head the preview was computed against; the main branch MUST NOT change; branch names MUST be unique.
- **FR-009**: Creation MUST be refused when the song changed since the preview (stale), the workspace is read-only, the template is unknown, the song has varying bar lengths, or the alternative would break a lock; nothing is stored on refusal.
- **FR-010**: Without a workspace, "Create alternative" MUST write the adapted song to a new file chosen by the person and MUST refuse an existing path; the open song, its undo history and its file MUST be unchanged.
- **FR-011**: Every action MUST be reachable from the keyboard, with accessible names, and the status line MUST say what was stored where (or why nothing was stored).
- **FR-012**: The feature MUST NOT contact any network service or provider; it handles no prompts, transcripts or credentials, and writes only to the open workspace or to the file path the person chooses.

### Key Entities

- **Template summary**: catalog entry fields shown in the list.
- **Adaptation plan**: per template section - source section, repeat/cut counts, silent tracks; totals and notices.
- **Draft alternative**: the adapted song plus where it is stored (alternative branch and version, or file).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of catalog templates are listed and their detail equals the catalog data.
- **SC-002**: For every catalog template applied to the fixture songs, the adapted song validates, has exactly the template's sections and total bars, and unique note ids.
- **SC-003**: In 100% of tested creations the main branch head (token and content) and the open song are unchanged afterwards; a new branch holds the alternative.
- **SC-004**: 100% of tested refusals (stale, read-only, unknown template, varying metre, broken lock, existing file) store nothing.
- **SC-005**: Adapting a 100,000-note song to the longest catalog template completes in the test; the time is recorded as a measurement only.

## Assumptions

- Adaptation re-arranges existing material only; it does not generate new notes. Generating a new song from a template remains the existing compose path (MG-251 templates in song generation) and is unchanged.
- The panel is undocked, like MG-437..MG-441, until the studio shell hosts it (MG-392..406); capability-map rows record it.
- The tempo map of the alternative keeps the song's initial tempo and metre; later tempo changes are dropped with a notice (they belong to sections that move).
- Opening the alternative branch in the studio is the branch/version features' job; this feature reports its name.
