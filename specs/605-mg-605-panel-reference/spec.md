# Feature Specification: MG-605 Panel reference

**Feature Branch**: `605-mg-605-panel-reference`

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-605 Panel reference: Generated reference of every panel and page: what it does, why and when it is needed, where it lives in the Studio tab pages and the Panels tab, and its keys. Generated from the MG-584 IA catalogue (docs/round4/ux/ia-catalogue.json) into docs/round4/panel-reference.md by a generator script; a checker registered in CTest fails on any undocumented or stale panel. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Generated from the IA catalogue; checker fails on any undocumented panel. Preserve existing functionality and approved Round 3 decisions."

**Dependency and divergence**: The plan names MG-604 as the conservative sequencing predecessor. The lead ordered
MG-605 first in this worktree because it is generated from the MG-584 catalogue that already exists, and MG-604 must
describe the final layout; MG-605 does not read anything MG-604 produces (divergence note). MG-596..MG-602 (Studio
pages, Panels tab, palette, panel help, review hub, settings, levels) are landing in parallel; the reference renders
whatever homes the catalogue holds at the time and is regenerated when they change it.

This is a documentation feature: it produces a generated Markdown reference, its generator/checker script and a CTest
registration. It changes no C++ code and no catalogue content.

## Clarifications

### Session 2026-12-02

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker.

- Q: Does the checker also compare against the studio source code (for example the Panels tab registry of MG-597)? → A: No. The chain is code → UX inventory → catalogue (checked by `governance.ia_catalogue`) → reference (checked here). The reference checker trusts the catalogue as its single source; a panel added in code without a catalogue item is caught by `governance.ia_catalogue`.
- Q: Which section holds an item whose home type is `retire`, `palette` or `settings`? → A: Its own section ("Retired", "Command palette only", "Settings window"); a section with no items prints "None." so the structure is fixed. Retired entries keep the catalogue reason.
- Q: How is "when you need it" phrased? → A: From catalogue fields only: frequency (every_session → "Every session", sometimes → "Sometimes", rare → "Rarely"), task, users (with underscores replaced by spaces) and "primary task" when `primary` is true. No invented prose.
- Q: Does the reference copy the help text or link to MG-599 help? → A: It copies the catalogue help line verbatim; MG-599 help buttons link to the entry anchor. If the catalogue help changes, the reference goes stale and the checker fails until it is regenerated.
- Q: Is the generated file committed? → A: Yes, docs/round4/panel-reference.md is committed (readable on GitHub without running anything); the checker compares the committed bytes to a fresh render.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Look up what a panel is for and where it is (Priority: P1)

A person sees a panel name (in the Panels tab list, a help button, the command palette or a guide) and opens the panel
reference. Under that panel's entry they read what it does, why and when they need it (task, who uses it, how often),
where it lives on the Studio tab pages (page and region) and in the Panels tab (group), the keys that reach it, and
the help line the studio shows for it.

**Why this priority**: The owner asked that every panel have a designed and documented place and purpose (Round 4
mission); this is the user-facing form of that documentation and the target of the MG-599 help buttons (R4-D19).

**Independent Test**: For any panel id in the catalogue, the reference has exactly one entry with the id's anchor and
every field filled.

**Acceptance Scenarios**:

1. **Given** the catalogue, **When** the reference is generated, **Then** every page, window area, dock, dock tab, panel and dialog item has exactly one entry with name, what it does, when you need it, Studio home, Panels group, keys and help text.
2. **Given** an entry, **When** a person follows a link to `panel-reference.md#<anchor>`, **Then** it lands on that entry; the anchor is derived from the catalogue id by one documented rule.

---

### User Story 2 - The reference can never silently go out of date (Priority: P1)

A developer adds, renames or moves a panel in the catalogue (MG-596..MG-602 do this) and forgets the reference. The
CTest check fails and names the missing, stale or extra entries until the reference is regenerated.

**Why this priority**: Plan acceptance: "Generated from the IA catalogue; checker fails on any undocumented panel".

**Independent Test**: Seeded negative cases (missing entry, changed field, extra entry, hand edit) each fail the
checker with a named defect.

**Acceptance Scenarios**:

1. **Given** a catalogue panel without an entry in the committed reference, **When** the checker runs, **Then** it reports `undocumented <id>` and exits non-zero.
2. **Given** a committed reference whose text differs from what the generator produces, **When** the checker runs, **Then** it reports `stale` with the first differing line and exits non-zero.
3. **Given** an entry whose id is no longer in the catalogue, **When** the checker runs, **Then** it reports `extra <id>`.
4. **Given** an up-to-date reference, **When** the checker runs, **Then** it prints the counts and "0 defects" and exits 0.

---

### User Story 3 - Browse the reference by page and group (Priority: P2)

A person who wants an overview reads the reference from the top: the Studio pages with their keys, then the Panels tab
groups, each listing its panels with links to their entries, then the entries grouped by Studio page.

**Why this priority**: Overview and navigation; useful but secondary to lookup and freshness.

**Independent Test**: Every Panels group in the catalogue has an overview row listing exactly the panels whose
`panels_group` is that group, each linked to an entry that exists.

**Acceptance Scenarios**:

1. **Given** the catalogue's eight Panels groups, **When** the reference is generated, **Then** the overview lists all eight in catalogue order with their purpose and member links.
2. **Given** an item without a Panels group (pages, areas, dialogs), **When** rendered, **Then** its Panels group reads "Not anchored in the Panels tab" instead of a blank.

### Edge Cases

- A catalogue item whose home is `retire`: listed in a "Retired" section with the reason, not as a live panel; an empty section prints "None."
- An item whose home is the command palette or a Settings section: its "Where" says so in words.
- Missing or unreadable catalogue, invalid JSON, an item without a required field, an unknown Panels group or Studio page: checker reports an `input` defect naming the item, never a traceback, and exits non-zero.
- Text containing `|` or line breaks: escaped so the Markdown stays valid.
- Two items rendering to the same anchor: `duplicate_anchor` defect.
- Items that are not panels or pages (menus, menu commands): out of scope for the reference; the command palette (MG-598) documents commands.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reference MUST be generated only from docs/round4/ux/ia-catalogue.json; no hand-written per-panel text.
- **FR-002**: The reference MUST contain exactly one entry for every catalogue item of kind page, area, dock, tab, panel and dialog (the "documented kinds"), and no other entries.
- **FR-003**: Each entry MUST show: name, catalogue id, kind, what it does (purpose), when you need it (task, users, frequency, primary or not), where it lives on the Studio tab (home in words), where it lives in the Panels tab (group or "Not anchored in the Panels tab"), keys, the studio help line, the state today and the Round 4 feature that moves it.
- **FR-004**: Each entry MUST carry a stable anchor derived from the id (lower-case, every character other than a-z and 0-9 replaced by `-`, runs collapsed, prefixed `ref-`), so help buttons (MG-599) and guides can link to it.
- **FR-005**: The reference MUST start with a "generated, do not edit" header naming the generator command and the CTest name, then the Studio pages, the Panels tab groups with linked members, then entries grouped by Studio page (Start, Create, Edit, Arrange, Review, Header, Panels tab only, Settings window, Command palette only, Retired).
- **FR-006**: One script MUST both write (`--write`) and check (default) the reference; the check MUST report `undocumented`, `extra`, `duplicate_anchor`, `field`, `stale` and `input` defects, one line each, then a summary line, and exit 1 on any defect.
- **FR-007**: The check MUST be registered in CTest as `docs.panel_reference`, with a negative self-test `docs.panel_reference_negative` that seeds every defect class and proves each is detected.
- **FR-008**: Output MUST be deterministic (same catalogue, same bytes; LF line endings; catalogue order within a section).
- **FR-009**: The script MUST read files only and never touch the network.

### Non-functional Requirements

- **NFR-001**: The check runs in the Release suite with the other `docs.*` checks and needs no native build.
- **NFR-002**: Wording describes design homes truthfully: an item not yet moved says its state today from the catalogue; nothing claims a layout that the catalogue does not hold.

### Non-goals

- Editing catalogue content, studio code or help buttons (MG-599 owns help buttons; MG-584 owns the catalogue).
- Documenting menu commands (MG-598 palette) or writing tutorials (MG-604 guide).
- Screenshots.

### Key Entities

- **Catalogue item**: id, kind, name, purpose, users, frequency, task, primary, current, home (type, target, reason), panels_group, keys, help, moved_by.
- **Reference entry**: the rendered block for one item, identified by its anchor.
- **Defect**: class, item id or line, message.

### Data ownership

The catalogue (MG-584) owns all content; the reference is a derived artifact owned by the generator; MG-599 consumes
the anchors.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of catalogue items of the documented kinds have exactly one entry (0 undocumented, 0 extra).
- **SC-002**: Each of the 6 seeded defect classes is detected by the negative self-test (6 of 6).
- **SC-003**: Regenerating from an unchanged catalogue changes 0 bytes.
- **SC-004**: Every Panels group member link resolves to an entry in the same document (0 broken anchors).

## Assumptions

- "Every panel and page" means the documented kinds above; dialogs are included because Settings (MG-601) and the
  composition wizard are window-level places a person needs to find; menus and commands are not.
- Studio page names and Panels group names come from the catalogue lists; the Panels tab key is whatever the catalogue
  says (catalogue today: Ctrl+0; MG-597 may change it and the reference follows on regeneration).
- MG-599 links to anchors with the documented rule; if MG-599 lands first with another rule, the rule is reconciled
  in a follow-up rather than guessed.
