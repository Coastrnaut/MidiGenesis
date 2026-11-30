# Feature Specification: MG-256 Generator UX

**Feature Branch**: `worktree-agent-a4396ff705c70cfd1` (spec directory `256-mg-256-generator-ux`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-256 Generator UX: Expose strategies, parameter controls, search, preview, role filtering and pinned seeds in GUI and CLI. Studio \"Generators\" dock: browse/search/filter the 292 strategies by text, category, role and seed policy; show metadata (description, provenance, roles, seed policy and reason, parameters); edit parameters within declared ranges; choose seed and pin it per strategy; preview the strategy on the current composition context and bar region without changing the document; keep two preview candidates A/B and compare their metrics; apply a preview to a track through the existing undoable transaction path (locks honoured, via the MG-254 pipeline apply); export a preview as MIDI. CLI: `midigenesis strategies` (search/filter, pinned seeds) and `midigenesis preview` (params, seed or pinned seed, role, bars, MIDI export). Every interactive control has an accessible name (Qt 6.8 CI rule) and is keyboard reachable; no network. Measurable acceptance: native Qt interaction tests (offscreen) and headless tests for selection and export."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner
approval. No genuine blocker found.

- Q: Which metrics does the A/B comparison show? → A: All registered symbolic metrics of each candidate as a single-track composition in the current context, listed by largest absolute difference first (the MG-276 difference table); values are measurements, not judgements.
- Q: How are the target track and role chosen? → A: A target selector lists "New track" plus the document's tracks (locked ones marked); the role selector defaults to the strategy's first role and is limited to its declared roles; choosing an existing track uses that track (role compatibility checked by the pipeline apply).
- Q: What is the default bar region? → A: Start bar 0 and 8 bars (bounded 1..64 like MG-254 pipelines); the user can change both.
- Q: Which keyboard bindings are guaranteed? → A: Ctrl+F focuses search; arrow keys move in the strategy table; Enter in the table previews; panel shortcuts Alt+P Preview, Alt+A Apply, Alt+E Export, Alt+K/Alt+B keep as A/B, Alt+R reset parameters (shown in the button labels); Tab reaches every control in visual order.
- Q: What is the pins file format and how strict is it? → A: JSON `{"schema":"midigenesis.pins","version":1,"pins":{"<strategy id>":<seed>}}` with a closed key set; unknown strategy ids and negative or non-integer seeds are refused with typed `pins.*` errors.

## Baseline (before this feature)

The studio has no way to browse the 292 catalog strategies: a composer can only pick strategies indirectly through
genre presets, the MGL editor or selective regeneration (which takes no parameters). The CLI lists all strategies
unfiltered (`midigenesis catalog`) and describes one on a fixed fixture; it cannot search, filter, set parameters or
seeds, or export a strategy's output.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find a strategy (Priority: P1)

A composer opens the Generators panel, types words into a search box and narrows by category, role and seed policy;
the list updates and shows each strategy's id, name, category, roles and seed policy; selecting one shows its full
description, provenance, roles, seed policy (with the reason when not open) and parameter ranges.

**Why this priority**: Without discovery the catalog is unusable in the studio.

**Independent Test**: Offscreen UI test types a query and sets filters, checks the row count against the same query
run headlessly on the catalog, selects a row with the keyboard and checks the details text.

**Acceptance Scenarios**:

1. **Given** the panel, **When** the user types "euclid" and selects role "drums", **Then** only strategies whose text matches every word and that support drums are listed, in id order.
2. **Given** a selection, **When** it changes, **Then** the details show description, provenance, roles, seed policy (and reason) and every parameter with its range and default.
3. **Given** no match, **Then** the list is empty and a status line says so.

---

### User Story 2 - Preview and compare without changing the document (Priority: P1)

The composer sets parameters (bounded by the declared ranges), a seed and the target role/track and bar region, and
previews. The preview never changes the composition. Two previews can be kept as candidates A and B; a comparison
table lists their metric differences.

**Independent Test**: Preview twice with different seeds into A and B; the document is byte-identical before and
after; the comparison table has one row per compared metric; the preview equals a headless preview of the same
request.

**Acceptance Scenarios**:

1. **Given** a selected strategy, **When** Preview is pressed, **Then** a note count and fingerprint are shown and the document is unchanged.
2. **Given** candidates A and B, **When** Compare is shown, **Then** metric values for both and their differences are listed, largest absolute difference first.
3. **Given** a parameter outside its range, **Then** the control does not accept it (bounded spin box) and the headless path refuses it with a typed error.

---

### User Story 3 - Apply through the undoable transaction path (Priority: P1)

The composer applies the current preview to the target track over the chosen bars. The change is one undo step;
locked tracks are refused with a message; locked notes and events outside the region are unchanged.

**Independent Test**: Apply, check notes in the region equal the preview, undo, check the document equals the
original; apply to a locked track and get a refusal with the document unchanged.

**Acceptance Scenarios**:

1. **Given** a preview, **When** Apply is pressed, **Then** the region's unlocked notes are replaced by the preview notes in one undoable step.
2. **Given** a locked target track, **When** Apply is pressed, **Then** nothing changes and the status explains the lock.

---

### User Story 4 - Pinned seeds and export (Priority: P2)

The composer pins a seed for a strategy so it is reused by default; pins persist across sessions (studio settings)
and are usable from the CLI through a pins file. A preview can be exported as a MIDI file, in the studio and headless.

**Independent Test**: Pin, recreate the panel with the same settings file and see the seed restored; CLI preview
with a pins file uses the pinned seed and writes a MIDI file whose content matches the headless preview.

**Acceptance Scenarios**:

1. **Given** a pinned seed, **When** the strategy is selected again (also after restart), **Then** the seed control shows the pinned seed.
2. **Given** `midigenesis preview ID --pins FILE --out F.mid` without `--seed`, **Then** the pinned seed is used and the file is written.
3. **Given** Export, **Then** a single-track MIDI file of the preview is written.

---

### User Story 5 - Accessible and keyboard-operable (Priority: P1)

Every interactive control has an accessible name and can be reached and operated with the keyboard (tab order,
shortcuts for actions, Enter on the list previews).

**Independent Test**: The UI test walks all interactive children and asserts non-empty accessible names; it drives
search, selection, preview and apply using keyboard events only.

### Edge Cases

- Strategy refuses the context (typed error): the preview status shows the error code; Apply stays disabled.
- Empty preview (no notes): allowed; Apply replaces the region with nothing (explicit, undoable).
- Target role is percussion but strategy is pitched (or vice versa): refused with the pipeline type error.
- Region beyond the composition end: allowed (as in MG-254).
- Pins file malformed or containing unknown keys: refused with a typed error; the studio falls back to no pins and says so.
- Disabled strategies are listed only when "include disabled" is set and cannot be previewed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A headless query MUST filter strategies by free text (case-insensitive, every whitespace-separated word must occur in id, name, category, description or provenance), category, role and seed policy, optionally including disabled strategies, sorted by id.
- **FR-002**: The studio MUST provide a Generators panel with search, category, role and seed-policy filters, a strategy table and a details view showing description, provenance, roles, seed policy and reason, parameters (range and default).
- **FR-003**: Parameter controls MUST be bounded to the declared ranges and default to the declared defaults; a reset control restores defaults.
- **FR-004**: Preview MUST run the selected strategy with the chosen parameters, seed, role/track and bar region on the current composition's context (tempo, meter, key, harmony) and MUST NOT change the document; the same request headlessly MUST give identical notes.
- **FR-005**: Two preview candidates (A and B) MUST be storable, and a comparison MUST list registered metric values of both single-track previews and their differences.
- **FR-006**: Apply MUST write the current preview through one undoable document step using the MG-254 lock-aware transactional apply (locked tracks refused, locked notes and out-of-region events preserved).
- **FR-007**: Pinned seeds MUST be settable per strategy, persisted in studio settings and in a pins file format (schema `midigenesis.pins` v1) shared with the CLI.
- **FR-008**: Export MUST write a single-track MIDI file of the current preview (studio) and of a CLI preview (`--out`).
- **FR-009**: CLI `midigenesis strategies` MUST support `--search`, `--category`, `--role`, `--seed-policy`, `--include-disabled` and `--pins`, printing one line per strategy and a count; CLI `midigenesis preview ID` MUST support `--param k=v[,k=v...]` (one comma-separated list), `--seed`, `--pins`, `--role`, `--start-bar`, `--bars`, `--out`.
- **FR-010**: Every interactive control MUST have a non-empty accessible name and be reachable by keyboard; Ctrl+F focuses search, Enter on the strategy list previews, and actions have panel shortcuts shown in their labels (Alt+P preview, Alt+A apply, Alt+E export, Alt+K / Alt+B keep as A / B, Alt+R reset parameters).
- **FR-011**: No network access; no strategy, fixture, MCP golden or baseline change.

### Key Entities

- **Strategy query**: text, category, role, seed policy, include-disabled.
- **Preview request**: strategy, parameters, seed, role, target track, start bar, bars.
- **Preview candidate**: request, notes, fingerprint, single-track metrics.
- **Pins**: strategy id to seed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 5 representative queries the studio list equals the headless query result (same ids, same order).
- **SC-002**: Preview leaves the document byte-identical in 100% of tested cases; apply + undo restores it exactly.
- **SC-003**: 100% of interactive controls in the panel have accessible names; the full find-preview-apply flow is completed with keyboard input only in the UI test.
- **SC-004**: CLI preview export is byte-identical across two runs and matches the headless preview fingerprint.
- **SC-005**: Filtering the full catalog updates the list in under 100 ms on the reference machine (measured in the UI test).

## Assumptions

- Autonomous defaults (not owner approvals): the panel is a dock tabified with the existing right-side docks; previews use the MG-254 one-stage pipeline (so preview and apply agree exactly); comparison uses the registered symbolic metric set; at most two stored candidates.
- Preview audio playback is out of scope (MIDI export and the existing transport cover listening by the user); no perceptual claims.
- Pins file location for the CLI is explicit (`--pins FILE`); the studio stores pins in its settings file.
