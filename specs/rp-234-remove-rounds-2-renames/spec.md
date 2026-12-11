# Feature Specification: Remove rounds 2 - renames by purpose (RP-234)

**Feature Directory**: `specs/rp-234-remove-rounds-2-renames`
**Created**: 2026-12-10
**Status**: Draft (planning only; renames blocked on engineering B26)
**Input**: Research ledger RP-234 (docs/lab/paper/ledger.json, bound 2026-12-10 from alloc-research.md, owner 18:05 EST
"Draft and bind tonight"). Predecessor RP-233 (48 live paths, allow-list). Engineering co-requisite B26 (readers of
renamed research paths, no MG id yet), landing in the same gated change; reader check MG-1053/1006 (B17).

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:14**: "its needs to remove all mentions of rounds and things from tests and source code and documentation. we
  dont work in rounds anymore, its just current engineering work and the feature backlog, that is a big part of the
  refactor and simplification"
- **O-18:15**: "All live files; frozen kept (Rec.)" (for this row it supersedes steer §4's "no folder renames").

## Context

RP-233 lists 48 live paths that contain a round word: 26 under `docs/lab/round6/e17-transition-variants/`, 19 under
`docs/lab/round6/tools/`, `docs/lab/round6/power-recheck.md`, `docs/lab/round6/ledger.json` and
`docs/lab/agents/steering/round7-research-design.md`. This feature gives each a purpose name or a reason it cannot move,
with its full reader list, so the rename and engineering's reader change (B26) can land together in one gated change.
Tonight only the table is produced; nothing is renamed.

**Terms**

- **Reader**: a tracked file that names the path (repository-wide search for the path text, holdout excluded).
- **Reader kinds**: `code` (tests, tools, scripts, cmake, src), `gated-spec` (a gated `specs/NNN-mg-*` folder),
  `rp-spec` (a research `specs/rp-*` folder), `dated` (a file under an RP-233 dated-record or this-inventory allow-list
  entry), `living` (any other doc).
- **Dangling reader**: a reader that still names the old path after the rename.
- **Purpose name**: a name that says what the file is for, with no round word.

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: May a path with a `gated-spec` or `code` reader that cannot change in the same change be renamed? → A: no. Gated MG
  specs are frozen after their gate (CLAUDE.md "never edit a gated feature's specs/ folder after its gate"); such a path
  is marked `cannot-move` with the reader named, and goes to the allow-list instead.
- Q: Readers that are dated records (never edited) would dangle after a rename; does that fail "0 dangling readers"? →
  A: yes as the acceptance is written. The plan lists them per path and offers two routes for the research lead: (a) count
  only living, rp-spec and code readers as "must not dangle" (dated records keep the old name as history), or (b) keep
  the path. Until the lead chooses, (b) is the default.
- Q: Who renames engineering-owned paths (`agents/steering/round7-research-design.md`)? → A: engineering, in its own
  change; research proposes the name.
- Q: Are `docs/lab/round7/` and `docs/lab/round8/` renamed here? → A: no; they are allow-listed dated-record folders
  (RP-233) and go to RP-237 (one labelled history area), which may move dated records byte-identical.
- Q: Where does the rename table live? → A: in `plan.md` of this feature (a plan, not a record); the implementation later
  writes a record under `docs/lab/research-review-audit/rp-234/`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rename table ready for the gated change (Priority: P1)

The research lead and engineering see, for every live path, the purpose name or the reason it stays, and every reader.

**Independent Test**: every one of the 48 live paths appears in the table with a decision and reader counts by kind that
match a repeat of the documented search.

**Acceptance Scenarios**:

1. **Given** the table, **When** the 48 RP-233 live paths are compared with it, **Then** each appears once.
2. **Given** a path marked `rename`, **When** its readers are read, **Then** none is `gated-spec`, and every `code`
   reader is listed by path for B26.

### User Story 2 - Nothing moves tonight (Priority: P1)

**Independent Test**: `git status --short` shows no rename and no deleted file.

### Edge Cases

- A folder whose manifest (`manifest.sha256`) is named by gated specs: the folder moves only as a whole or not at all.
- A tool folder that generates a registered or gated file: it stays with its output or is retired by the C++ port.
- A renamed file named in a research ledger evidence path of a done feature: listed as a `dated` reader.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The table MUST cover all 48 RP-233 live paths (folders may be grouped when every file shares one decision).
- **FR-002**: Each row MUST give old path, decision (`rename`, `cannot-move`, `engineering`, `RP-237`), purpose name when
  renamed, and reader counts by kind with the code and gated-spec readers listed by path.
- **FR-003**: No registration, frozen.json-named, hash-pinned or gated-spec path MAY be proposed for a move.
- **FR-004**: The reader search MUST be documented as one plain command that excludes the holdout.
- **FR-005**: Nothing MAY be renamed, moved or deleted by this run.
- **FR-006**: The plan MUST state what B26 must change in the same gated change.

### Key Entities

- **Rename row**: old path, decision, purpose name, readers by kind, B26 items, note.

## Success Criteria *(mandatory)*

- **SC-001**: 48 of 48 live paths decided.
- **SC-002**: 0 rename rows with a gated-spec reader.
- **SC-003**: 0 files renamed tonight.
- **SC-004** (at implementation, later): 0 dangling readers of the chosen kinds after the gated change.

## Assumptions

- RP-233 walk commit 23c675bff is current for these paths (checked: no change to them since).
- B26 gets an MG id from engineering; the rename and B26 land in one gated change.
