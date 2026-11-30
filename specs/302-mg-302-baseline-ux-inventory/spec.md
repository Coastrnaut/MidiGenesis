# Feature Specification: MG-302 Baseline UX inventory

**Feature Branch**: `worktree-agent-a412c00394fbe84b7` (spec directory `302-mg-302-baseline-ux-inventory`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-302 Baseline UX inventory: Inventory every studio dock, action, menu, dialog, keyboard path and current screenshot on Windows. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Catalog current workflows, duplicate controls and known gaps; label actual vs conceptual screenshots. Preserve existing functionality and approved Round 3 decisions. Lead brief: build a native tool that enumerates the live MainWindow widget tree offscreen (menus, QAction texts/shortcuts/objectNames, docks, controls, dialogs reachable from menus) into machine-generated docs/round3/ux/inventory.json + inventory.md; native screenshots of the main window and each dock via QWidget::grab() with the offscreen or windows platform, each labelled with capture method; PNGs under docs/round3/ux/screenshots/ only if under ~200 KB each, otherwise under .autonomy/evidence/MG-302/; catalog workflows, duplicate controls (provider panels, workbench vs composer session) and known gaps; a CTest regenerates the inventory and fails on drift."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blocker identified.

- Q: Which controls count as "interactive" for the per-dock control list? → A: Buttons (push, tool, radio, check), combo boxes, line edits, plain/rich text editors, spin boxes, sliders, list/table/tree views, tab bars, group boxes that are checkable, and the custom central editors. Plain labels, layouts, splitters and scroll bars are excluded (they are not task controls); label text is not recorded so no data-dependent text or paths enter the inventory.
- Q: How is a control identified when it has no internal name? → A: `control:<owner>/<Type>:<text-or-accessible-name>` (text normalized: mnemonics removed, whitespace collapsed, truncated at 40 chars); if no text, `<Type>#<n>` with n = 1-based order of that type in the owner's depth-first child order; duplicates get a `~<n>` suffix. Owner is the dock internal name, `central`, or the dialog name.
- Q: What is drift-checked and what is not? → A: Only `inventory.json` (and the `inventory.md` rendered from it) is compared byte-for-byte; screenshots and their manifest are evidence only, regenerated on demand, because fonts, DPI and anti-aliasing differ between machines. The catalog reference check runs in the same test.
- Q: Where does the curated catalog (workflows, duplicates, gaps) live and how are references written? → A: Hand-written `docs/round3/ux/baseline-review.md`; every inventory identifier is written in backticks with its prefix (`action:`, `dock:`, `control:`, `dialog:`, `menu:`); the checker extracts all such backticked identifiers and requires each to resolve. Computed gaps live in the generated inventory, not the review.
- Q: What happens when the tool meets a failure (studio construction fails, a dialog cannot be opened, a path would leak)? → A: The tool exits non-zero with one `ERROR` line and writes nothing partial (writes to a temporary file then renames); the drift test then fails. A missing optional dock (e.g. Library when the database cannot open) is recorded as absent rather than failing, but with fresh temporary settings it is always present, so its absence would itself be drift.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Machine-generated inventory of the current studio (Priority: P1)

A Round 3 designer (and every later Round 3 feature: task analysis, information architecture, dock
consolidation, keyboard action map) needs one authoritative, complete list of what the current studio
actually offers: every menu, every menu action with its visible text, internal name and keyboard shortcut,
every dock panel with its title, default area and tab group, the interactive controls inside each dock and
the central editors, and every dialog a user can reach from the menus. The list must be produced from the
running studio itself, not written by hand, so it cannot silently diverge from the product.

**Why this priority**: every later UX decision in Round 3 references concrete existing controls; a hand-written
list would be incomplete and drift with every merge.

**Independent Test**: run the inventory tool against the built studio; it writes the inventory data file and
its readable rendering; rerunning produces byte-identical output; the drift test passes against the
committed copy and fails when one committed entry is altered.

**Acceptance Scenarios**:

1. **Given** the built studio, **When** the inventory tool runs without a display, **Then** it enumerates all menus (7 at baseline) and every action in them (text, internal name, shortcut, checkable state, status tip), all docks (14 at baseline) (title, internal name, area, tab group, initial visibility, panel type) and the central timeline and piano roll.
2. **Given** a dock panel, **When** it is inventoried, **Then** each interactive control (buttons, check boxes, selectors, text fields, numeric fields, lists, tables, trees, tab bars) is listed with a stable identifier, its type, visible text or accessible name, and whether it has an internal name and an accessible name.
3. **Given** the menus, **When** dialogs are inventoried, **Then** every dialog a user can reach from a menu action or a panel (wizard, extensions, consent, file pickers, message boxes, input pickers) is listed with how it is reached and whether it was opened live or found by source scan.
4. **Given** two consecutive runs on the same build, **When** outputs are compared, **Then** they are byte-identical (no timestamps, absolute paths, pixel geometry or memory addresses in the committed inventory).
5. **Given** a committed inventory, **When** the studio gains, loses or renames a menu action, dock or control, **Then** the drift test fails and names the changed entries.

---

### User Story 2 - Actual screenshots, honestly labelled (Priority: P1)

The designer needs current screenshots of the main window and of each dock on Windows, each labelled with how
it was captured (native capture of the real widget, which windowing platform, which theme) so nobody mistakes
a capture for a design drawing or vice versa.

**Why this priority**: the acceptance gate demands labelling actual versus conceptual screenshots; later
wireframes (MG-311) will be conceptual and must be distinguishable.

**Independent Test**: run the capture mode; one image per dock plus the main window is written; the manifest
lists each image with method, platform, size in bytes and SHA-256; every image is either committed (when small)
or kept in the evidence folder and referenced.

**Acceptance Scenarios**:

1. **Given** the capture mode, **When** it runs, **Then** it writes an image of the main window and of each dock's content, produced by rendering the real widgets of the running studio, and a manifest entry per image with label "actual", capture method, platform plugin, theme, pixel size, byte size and SHA-256.
2. **Given** an image of at most 200 KB, **When** it is stored, **Then** it is committed under `docs/round3/ux/screenshots/`; a larger image stays under `.autonomy/evidence/MG-302/` and is referenced from the manifest with its hash.
3. **Given** the readable inventory, **When** it shows any image, **Then** the caption states "Actual capture" with method and platform; no conceptual drawing is presented in this feature.

---

### User Story 3 - Catalog of workflows, duplicate controls and known gaps (Priority: P2)

The designer needs a reviewed catalog of the current end-to-end workflows (compose, edit, plan, session,
workbench, provider setup, audition, export, library, recovery), of controls that duplicate one another (for
example several provider configuration panels; the composer session versus the composer workbench; theme
actions), and of known gaps (docks with no menu entry, actions without shortcuts, controls without accessible
names or internal names, dialogs only reachable from one place). Every entry must point at real inventory
identifiers so the catalog cannot reference controls that do not exist.

**Why this priority**: duplicates and gaps are the input to dock consolidation (MG-399) and task analysis
(MG-303); without references they cannot be checked.

**Independent Test**: the catalog checker verifies that every identifier referenced by the catalog exists in
the inventory, that each listed gap computed from the inventory (for example a dock with no menu entry) is
present, and fails on an invented identifier.

**Acceptance Scenarios**:

1. **Given** the catalog, **When** checked, **Then** every referenced identifier resolves to an inventory entry.
2. **Given** a dock with no menu action that shows it, **When** gaps are computed, **Then** it appears in the gap list automatically.
3. **Given** a catalog entry naming an identifier absent from the inventory, **When** checked, **Then** the checker fails and names it.

### Edge Cases

- The library database cannot be opened: the Library dock is then absent; the tool must run against fresh temporary settings so the inventory never depends on the developer's own settings, library or credentials.
- Controls created lazily (e.g. extensions dialog, consent dialog) are inventoried by opening them non-modally in the tool, never by `exec()` (which would block a headless run).
- Native file pickers and message boxes cannot be opened headlessly; they are recorded by source scan and labelled as such.
- Text containing temporary or user-profile paths must never reach the committed inventory; the tool fails if it would.
- No network: the tool must not construct any network request; provider panels stay in their offline default.
- A screenshot larger than the limit is never committed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The inventory tool MUST construct the real studio main window with isolated temporary settings, journal and library, no audio device and no autosave, and enumerate it without a visible display.
- **FR-002**: The inventory MUST list every top-level menu and every action in it with: visible text (mnemonic markers removed), internal name, portable shortcut text, checkable flag, status tip, and menu.
- **FR-003**: The inventory MUST list every dock with internal name, title, default area, tab group (docks sharing a tab stack), initially visible/raised state, panel type, and the menu action (if any) that shows it.
- **FR-004**: The inventory MUST list the interactive controls in each dock and in the central area with a deterministic stable identifier, control type, text, accessible name, and flags for missing internal name and missing accessible name.
- **FR-005**: The inventory MUST list every keyboard path: menu shortcuts, mnemonics, and widget-local actions/shortcuts found in the tree, and flag duplicate shortcut assignments.
- **FR-006**: The inventory MUST list dialogs reachable from the studio: dialogs the tool can open non-modally (enumerated live, with their controls) and static/native dialogs found by scanning the studio sources (labelled "source-scan"), each with its entry point.
- **FR-007**: The committed inventory MUST be deterministic and contain no absolute paths, timestamps or geometry; a readable rendering MUST be generated from the same data.
- **FR-008**: A screenshot mode MUST capture the main window and each dock's content by rendering the live widgets, and record per image: label "actual", method, platform plugin, theme, pixel size, bytes, SHA-256 and storage location.
- **FR-009**: Images at most 200 KB MUST be stored under `docs/round3/ux/screenshots/`; larger images MUST stay in `.autonomy/evidence/MG-302/` and only be referenced.
- **FR-010**: A curated catalog of workflows, duplicate controls and known gaps MUST exist; every identifier it references MUST resolve in the inventory, and computed gaps (docks without a menu entry, actions without shortcuts, controls lacking accessible or internal names, duplicate shortcuts) MUST be generated into the inventory automatically.
- **FR-011**: An automated test MUST regenerate the inventory and fail when it differs from the committed copy, naming the differing entries; a negative test MUST show the drift and reference checks fail on altered inputs.
- **FR-014**: Startup and close dialogs (recovery-journal offer, unsaved-changes question) MUST be included in the dialog list with entry `startup` / `close`.
- **FR-015**: Existing studio regressions (`studio.startup` and the `tests/gui` suites) MUST keep passing; the feature adds no studio code paths.
- **FR-013**: The tool MUST exit non-zero with an `ERROR` line and leave previously written files untouched when the studio cannot be built, a dialog cannot be enumerated, or output would contain an absolute or user-profile path.
- **FR-012**: The feature MUST NOT change studio behaviour; any change limited to adding missing internal names is out of scope here and is recorded as a gap instead.

### Key Entities

- **Inventory**: versioned data file (schema version, generator, menus, actions, docks, controls, dialogs, shortcuts, computed gaps).
- **Inventory identifier**: stable string such as `action:actionCompose`, `dock:dockComposerWorkbench`, `control:dockComposerWorkbench/<name>`, `dialog:<name>`, `menu:File`.
- **Screenshot manifest entry**: image file, label, capture method, platform, theme, pixel size, bytes, SHA-256, location.
- **Catalog**: curated workflows, duplicate groups and gaps, each referencing inventory identifiers.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of menus, menu actions and docks present in the running studio appear in the inventory (cross-checked by an independent count in the drift test).
- **SC-002**: Two runs on the same build produce byte-identical inventories.
- **SC-003**: Every screenshot carries an "actual" label and capture method; 0 conceptual images are presented as captures.
- **SC-004**: 100% of catalog references resolve; an invented reference makes the check fail.
- **SC-005**: Any added, removed or renamed action or dock makes the drift test fail.

## Assumptions

- Audience is the Round 3 design and engineering team; the studio is inventoried as of the current main.
- The "offscreen" platform is the CTest default; screenshots are also captured with the native "windows" platform without showing the window on screen, and each is labelled with the platform used.
- Light theme is the default capture theme; the dark and high-contrast themes are captured for the main window only.
- Controls without an internal name get an identifier derived from type and visible text (or position) inside their dock; this is stable as long as the panel layout is unchanged, which is exactly what the drift test should detect.
- Dialog geometry, fonts and anti-aliasing may vary between machines, so screenshots are evidence, not part of the drift test; only the structural inventory is drift-checked.
- No human-participant research: this is an automated structural inventory, not user research.

## Non-goals

- Redesigning, renaming or consolidating any control (MG-309, MG-399 and later).
- Usability measurement or heuristic scoring (MG-305, MG-314).
- Pixel-comparison of screenshots.
