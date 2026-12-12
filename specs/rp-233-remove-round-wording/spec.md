# Feature Specification: Remove round wording from research living docs (cleanup lane C)

**Feature Directory**: `specs/rp-233-remove-round-wording`
**Created**: 2026-12-12
**Status**: Draft
**Items**: RP-195, RP-233, RP-234, RP-235, RP-237, RP-303 (wave 4 of the rewording); RP-236 (draft only)
**Input**: Research cleanup lane C (owner direction 2026-12-12: cleanup and technical debt first). Owner basis,
verbatim (2026-12-10, PM relay): 18:14 "its needs to remove all mentions of rounds and things from tests and source
code and documentation. we dont work in rounds anymore, its just current engineering work and the feature backlog";
18:15 "All live files; frozen kept (Rec.)".

## Clarifications

### Session 2026-12-12

Autonomous run (owner overnight standing authorization): each answer is the recommended default, recorded as a
reversible lead-lane decision.

- Q: Which files form this wave? → A: The research-owned `.md` files that pass FR-001 and were not changed in waves 1-3,
  ranked by rewordable lines (hits left after blanking ids, paths, code spans and quotations); the exact list is fixed
  in plan.md.
- Q: Are run reports (for example `rp031-report.md`), generated reports (for example `cli-scriptability.md`, whose
  header names its generator) and steering records (`docs/lab/agents/steering/`) in scope? → A: No; they are records
  of a run, a generator output or a dated steering exchange, and stay.
- Q: Is a dated note at the top of a living study ("> Note 2026-12-05: ...") a dated block? → A: Yes; it stays unchanged.
- Q: What does a quoted frozen name inside living prose become (for example "the Round 6 prompts")? → A: The frozen
  record's file name or id stays if quoted; descriptive mentions become the named piece of work.
- Q: Is "cycle N" used for numbered periods? → A: Only for the paper's literature red-team review cycles if met; the
  planning periods use the named-work mapping of FR-003, as waves 1-3 did.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader of a living research doc sees backlog and feature terms (Priority: P1)

A person reading a living research document under `docs/lab` (outside `docs/lab/engineering/` and `docs/lab/owner/`)
meets "the feature backlog", a named piece of work (for example "the experiment work"), "cycle N" or an item id, not
"Round N" used as live planning.

**Why this priority**: it is the owner's stated goal and the measurable part of RP-195, RP-235 and RP-303.

**Independent Test**: run the wording emulation (`docs/lab/idea-inventory/rp-split/full/wording.py`, the same plain
search as `governance.no_round_wording`) on every changed file before and after; the after count is lower for each
file, and every remaining live line is one of the kept kinds (FR-004).

**Acceptance Scenarios**:

1. **Given** a chosen living doc with live round lines, **When** the wave is applied, **Then** each rewordable line
   uses a backlog, feature, cycle or id term and the per-file emulated count drops.
2. **Given** a line holding a path, file name, branch name, id (MG-, RP-, R6-, OD-R8-, FB-, E-numbers), commit, date
   or quotation, **When** the wave is applied, **Then** that token is byte-identical.
3. **Given** a frozen, dated, registered, hash-pinned or allow-listed file, **When** the wave is applied, **Then** it
   has 0 diff.

### User Story 2 - The owner can decide the rename and history-area moves from one list (Priority: P2)

The owner (or the lead) reads one proposed rename list (RP-234) and one proposed history-area list (RP-237), each path
with its reader count from a repository search, and decides without re-searching.

**Independent Test**: each listed path has a reader count reproducible by the stated search command; no path is
moved in this feature.

**Acceptance Scenarios**:

1. **Given** the list, **When** a reader re-runs the documented search for a path, **Then** the count matches.
2. **Given** a registration path or a path named in a frozen record, **When** the list is read, **Then** it is
   marked "cannot move" with its reason.

### User Story 3 - The research section of CLAUDE.md has a ready draft (Priority: P3)

The lead session receives a draft of the research section's new wording (RP-236) to confirm with the owner, without
CLAUDE.md being edited here.

**Independent Test**: the draft file exists, the emulation finds no live planning use of "round" in it apart from
quoted frozen names, and `git diff` shows no CLAUDE.md change.

### Edge Cases

- A word such as "round-trip", "round number" or "review round" (literature meaning) is not live wording; it stays.
- A line whose only hit is inside a path, id, branch name or quotation stays; it is counted as kept-by-token.
- A dated block (for example "Update 2026-12-09") inside a living file is a dated record and stays.
- A file present only on `research/paper` and not on `origin/main` is not edited; it is listed separately.
- A file with a reader in `src/`, `tools/`, `scripts/`, `tests/`, `cmake/` or `CMakeLists.txt`, or with
  `<!--count:` / `<!--status:` markers, or generated output, is not edited in this wave.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The wave MUST edit only files that exist on `origin/main`, are identical on `research/paper` and
  `origin/main`, lie under `docs/lab` outside `docs/lab/engineering/` and `docs/lab/owner/`, and are not in the
  research allow-list, the registration paths, a frozen, dated, hash-pinned or generated record, or a file with a
  code reader or count/status markers.
- **FR-002**: Every edit MUST stay inside its line (same line count; table rows keep their cell count), so line
  numbers cited elsewhere still match.
- **FR-003**: Replacement terms MUST be one of: "cycle N", a named backlog or piece of work (mapping of waves 1-3:
  Round 8 -> reengineering backlog or engineering master plan; Round 7 -> the platform and tooling work; Round 6 ->
  the experiment work; Round 5 -> MG-612..643), "the feature backlog", or an item id.
- **FR-004**: Paths, file names, branch names, ids, commits, dates, quotations and link targets MUST be unchanged.
- **FR-005**: No file or folder MUST be renamed or moved; RP-234 and RP-237 produce proposal lists only, each path with
  a reader count (files whose text names the path, from a plain search of the whole tracked tree with holdout paths
  excluded, split into research and engineering readers) and a movable yes/no with its reason.
- **FR-006**: RP-236 MUST produce `claude-md-draft.md` in this folder; CLAUDE.md MUST NOT change.
- **FR-007**: The record MUST give per-file live-line counts before and after by the emulation, and the total over the
  research-owned scan before and after, on `research/clean-c` and on `research/clean-research-c1`.
- **FR-008**: The same doc edits MUST be placed on a local branch `research/clean-research-c1` made from `origin/main`
  in its own worktree; nothing is pushed.
- **FR-009**: `status.md` MUST propose a status for each of the seven items (pass, partial, pending or draft) with its
  reason and evidence.
- **FR-010**: The wave MUST NOT edit src/, tests/, tools/, scripts/, cmake, ledger.json, the history-words allow-lists
  or ratchet, steer.md, codex-wave-*/codex-exchange-* files or docs/lab/owner/**, and MUST NOT open or list any path
  containing "holdout".

### Key Entities

- **Live line**: a line the emulation counts (a whole word of `research-terms.txt` or a joined prefix, not inside an
  other-meaning phrase or a kept name).
- **Wave record**: `wave-4.md` in this feature folder (not in `docs/lab/history-words/`, whose lists are out of
  scope): chosen files, per-line before/after summary, per-file counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every changed file has a lower emulated live-line count after than before; the totals are reported.
- **SC-002**: 0 diffs in frozen, dated, registered, hash-pinned or allow-listed files, and 0 changes to the paths,
  ids and quotations of changed lines (checked by comparing the token set of each changed line before and after).
- **SC-003**: 0 renamed or moved files; 0 CLAUDE.md changes.
- **SC-004**: The rename list and history-area list give a reader count for 100% of listed paths.
- **SC-005**: `research/clean-research-c1` holds the same doc diff as `research/clean-c` for the edited files.

## Assumptions

- The emulation matches the C++ check's live test (it is documented as such); allow-list name rows are applied by
  blanking kept names on the line, which is how the check classifies them.
- "cycle N" is used only where a numbered period is really meant; named work is preferred.
- Lines left live because their only hits are ids, paths or quotations are expected; the wave does not chase zero.
- Wave size is bounded to what one research agent can verify line by line in one session (about 10-20 files).
