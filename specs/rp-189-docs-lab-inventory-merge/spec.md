# Feature Specification: docs/lab inventory and merge plan toward fewer than 40 documents (RP-189)

**Feature Directory**: `specs/rp-189-docs-lab-inventory-merge`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-189 (docs/lab/paper/ledger.json, bound 2026-12-10 from alloc-research.md, owner 18:05 EST
"Draft and bind tonight"; steer.md 844e3741f). Description block b147 (`docs/lab/research-review-audit/agents-1210b/
b147-specify-inputs.md`, RP-189). Starting points: `docs/lab/research-review-audit/ledger-audit-2026-12-09.md` §4
(010fd163d), steer §11.10 Q7 (3294afcef), `docs/lab/research-review-audit/agents-1210/a9-paper-merge-map.md` (the
per-file map of `docs/lab/paper/`) and `docs/lab/research-review-audit/rev06-16-internal-paper-plan.md` §6.2 (the PLAN).

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "we need to make sure we have captured all the refacotinrg and simplification requirements for the code
  and documentation. the repo needs to be easier to read and understand, it shouldnt expect an understanding of regex to
  understand, it should only require english and basic programming skills"
- **O-18:14**: "its needs to remove all mentions of rounds and things from tests and source code and documentation. we
  dont work in rounds anymore, its just current engineering work and the feature backlog, that is a big part of the
  refactor and simplification"
- **O-18:15**: "All live files; frozen kept (Rec.)"
- **O-18:19**: "Yes, parked records only (Rec.)": only the parked documentation-system records are protected from the
  12-09 "delete, not archive" rule; the goal stays fewer than 40 documents.
- **O-18:22**: "Keep them, allow-listed (Rec.)": the literature review-round files and the repath-protected
  `docs/lab/round6` files stay and are allow-listed (used by RP-233).

## Context

steer §11.10 Q7 (owner "A One manual, honest count (Rec.)") sets a goal of fewer than 40 standalone maintained prose
documents, with the actual page, file and protected counts reported. Research's share is 19 files: 11 topic files and 8
byte-preserved records (a9 §1, PLAN §6.1). a9 maps the 562 files of `docs/lab/paper/`; the PLAN §6.2 maps the research
top-level notes and `research-review-audit/` in outline; the PLAN's last paragraph says the other research subfolders
(`round6/`, `round7/`, `round8/`, `songs/`, `songs2/`, `ep-pilot/`, `p1/`, `cycles/` and others) still need a map. This
feature makes the one inventory of every git-tracked file under `docs/lab/` outside `docs/lab/engineering/`, gives each
its owner, readers and class, and maps every living file to a target. It moves, renames and deletes nothing.

**Terms used in this spec**

- **In-scope file**: a path listed by `git ls-files` under `docs/lab/` that is not under `docs/lab/engineering/` and whose
  path does not contain the holdout folder name (the holdout is never listed, opened or searched).
- **Owner**: the session that edits the file (research, engineering, Mac session, or owner), taken from CLAUDE.md
  section ownership and the folder's README or authorship.
- **Reader**: another tracked file that names the in-scope file's path or file name. A **code reader** is under `src/`,
  `tools/`, `tests/`, `scripts/`, `cmake/` or `.github/`; a **doc reader** is any other tracked text file.
- **Class**: one of `registered` (on the registration list computed by `tools/ledger/repath.cpp`), `frozen` (frozen or
  pinned by sha256 in a named record, a9 §2.1 Q1-Q15), `parked` (parked documentation-system record, owner 18:19),
  `dated-record` (a dated review, audit or ruling record), `living` (maintained document), `data` (non-prose data or
  script file), `generated` (written by a tool).
- **Target**: one of the 19 research targets (topics T1-T11, records R1-R8, as numbered in a9 §1 and §2.2), or
  `engineering` (not in research's count), or `delete-after-X06`.
- **Action**: `keep` (the file is itself a target), `merge` (content goes to a target, then the file retires after
  X06), `retire-after-X06` (no content moves; history stays in git), `keep-protected` (registered, frozen or parked; never
  merged or edited by a wave), `engineering-decides` / `owner-decides` (not research's file; the owner session decides).
- **X06**: the closeout record after which deletions may run (RP-194).

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: Which files count? → A: every tracked file under `docs/lab/` outside `docs/lab/engineering/` (prose and data);
  counts are reported separately for prose (`.md`) and other files, so the honest-count rule of 11.10 Q7 holds.
- Q: Does this feature re-map `docs/lab/paper/`? → A: no; a9 is the per-file authority for `docs/lab/paper/`. The
  inventory carries a9's target per file (by a9's globs) and flags any file a9 does not cover.
- Q: Which list defines "registration path"? → A: the rule in `tools/ledger/repath.cpp` (`kRegistrationFixed`,
  `registrationPaths()` and the name words in `kRegistrationWords`), recomputed read-only on the inventory commit; the
  23-path figure quoted in briefs is checked against that recomputation and any difference is reported.
- Q: Is the parked DV list in scope? → A: the DV list and steer §11.10 live in `docs/lab/engineering/steer.md`
  (engineering-owned, outside this inventory); they are named as parked and keep in the map's notes. The one parked
  in-scope record is `docs/lab/process/documentation-modernization.md` (DOCMOD and DM lists).
- Q: How are reviews.md open items 21-22 handled when this feature edits no document? → A: item 22 (placement of inputs
  outside the split map) is closed by this map, which gives every such input a target; item 21 (owner adds the RP-001
  PDF) is carried unchanged with its owner wait. The disposition is written in the map; the one-line status edit to
  `reviews.md` is a task for the research lead's next consolidation wave (RP-223), not done here.
- Q: Where do outputs live? → A: `docs/lab/research-review-audit/rp-189/` (inventory TSV, map, counts); they are dated
  records that retire with the audit folder after X06.
- Q: How is a reader found? → A: a tracked text file (holdout excluded, the file itself and the rp-189/rp-233 output
  folders excluded) is a reader if it contains the full repository path, or the path relative to `docs/lab/`, or the
  file name when that file name is unique among in-scope files. Counts are a lower bound for links written in other
  relative forms (`../x.md`); the map says so.
- Q: Who owns folders that are not research's? → A: `macos.md` (Mac channel) and `eng-support/` are engineering;
  `owner/` is owner; the lab-wide `docs/lab/README.md` is shared (engineering edits, research rows point to
  `paper/README.md`); `process/` is shared with the parked record marked parked; every other in-scope folder is research.
  Non-research rows get target `engineering` or `owner` and are outside research's 19.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One inventory of every research-side file (Priority: P1)

The research lead needs one table listing every in-scope file with its owner, class and readers, so consolidation waves
(RP-223) and the deletion wave (RP-194) can be planned without another file walk.

**Why this priority**: every later wave, the RP-233 rounds inventory and engineering's MG-1099 map depend on it.

**Independent Test**: count the inventory's rows and compare with the documented `git ls-files` command on the same
commit; every row has a non-empty owner, class and reader count.

**Acceptance Scenarios**:

1. **Given** the inventory commit, **When** the documented listing command is rerun, **Then** its file count equals the
   inventory's row count and every listed path appears once.
2. **Given** any row, **When** it is read, **Then** it shows owner, class, code-reader count, doc-reader count and up to
   five code readers by path.
3. **Given** a path that contains the holdout folder name, **When** the inventory is searched for it, **Then** no row
   exists (the walk never listed it).

### User Story 2 - A target for every living file (Priority: P1)

The research lead needs every living file mapped to one of the 19 research targets (or to engineering, or to
retire-after-X06), so the count after the cut can be stated honestly.

**Why this priority**: the fewer-than-40 goal (11.10 Q7) is reached only when every folder has a map (PLAN §6.2 last
paragraph).

**Independent Test**: every `living`, `dated-record`, `data` and `generated` row has an action and a target; the map's
summary counts add up to the inventory total.

**Acceptance Scenarios**:

1. **Given** a living file under `docs/lab/paper/`, **When** its row is read, **Then** its target equals a9's target.
2. **Given** a file outside `docs/lab/paper/`, **When** its row is read, **Then** its target follows the PLAN §6.2 row
   or this feature's folder map, with the rule named.
3. **Given** the map, **When** its summary is read, **Then** it states research files after the cut (19), the 11.10 Q7
   total (< 40) and the counts of pages, files and protected files today.

### User Story 3 - Protected files are never in a merge list (Priority: P1)

Engineering and the research lead need certainty that no registered, frozen or parked file is scheduled for a merge or
deletion.

**Why this priority**: the owner's registration rule ("dont touch the experiment regrestration") and the 18:19 parked
rule.

**Independent Test**: filter the map for `merge` and `retire-after-X06`; intersect with the protected list; expect 0.

**Acceptance Scenarios**:

1. **Given** the registration list recomputed from repath.cpp's rule, **When** it is intersected with the merge and
   retire lists, **Then** the result is empty.
2. **Given** `docs/lab/process/documentation-modernization.md`, **When** its row is read, **Then** its class is `parked`
   and its action is `keep-protected`.

### User Story 4 - Shared walk for RP-233 (Priority: P2)

RP-233 needs the same file list and classes for its rounds inventory and allow-list.

**Independent Test**: RP-233's inventory names this feature's inventory TSV and commit as its file list.

**Acceptance Scenarios**:

1. **Given** the RP-189 inventory, **When** RP-233 classifies a path, **Then** it reuses the RP-189 class column without
   a second walk.

### Edge Cases

- A file a9 does not list (created after a9's commit 549c5d1ad) gets a row flagged `not-in-a9` and a proposed target.
- A file with the same base name in several folders: readers are counted only by full or folder-relative path, never by
  base name alone, when the base name is shared.
- Files with `.py` in research folders: class `data` (script), target `retire-after-X06` or engineering port, never a
  topic.
- Engineering-owned files outside `docs/lab/engineering/` (for example `macos.md`, `eng-support/`): owner engineering,
  target `engineering`, not in research's 19.
- Untracked files in the worktree are out of scope (other agents' in-flight work); the count is of tracked files only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The inventory MUST list every in-scope file once, as a tab-separated table with columns path, extension,
  owner, class, protected-reason, code-reader count, doc-reader count, code readers (up to five), target, action, rule.
- **FR-002**: The file list MUST come from one documented `git ls-files` command with a holdout exclusion, run on a
  named commit; the inventory header MUST name the command and commit.
- **FR-003**: Class `registered` MUST be assigned exactly to the in-scope paths that repath.cpp's rule protects on the
  inventory commit; the recomputed full list (in and out of scope) MUST be written beside the inventory with its count.
- **FR-004**: Class `frozen` MUST cover a9 §2.1 Q3-Q15 paths (Q1, Q2 and Q9 are `registered`), each with its reason.
- **FR-005**: `docs/lab/process/documentation-modernization.md` MUST be class `parked`, action `keep-protected`; the map
  MUST name the parked engineering-owned records (steer §11.10, the DV list) as keep without inventory rows.
- **FR-006**: Every `docs/lab/paper/` row MUST carry a9's target; any difference MUST be listed with a reason.
- **FR-007**: Every row outside `docs/lab/paper/` MUST carry a target from the PLAN §6.2 or from this feature's folder
  map, with the rule named in the `rule` column.
- **FR-008**: The map MUST state: in-scope files today (all and `.md`), protected files today, research files after the
  cut (target 19), and the 11.10 Q7 total (< 40) with engineering's share quoted from its source, not invented.
- **FR-009**: No `registered`, `frozen` or `parked` row MAY have action `merge` or `retire-after-X06` (except the a9
  Q10-Q14 hash-pinned working files, which retire only after X06 plus an explicit amendment, with bytes kept at a named
  commit, exactly as a9 §2.1 states; these are counted separately).
- **FR-010**: The map MUST record reviews.md item 22 as closed by the map (with the targets of the inputs it names) and
  item 21 as carried (owner adds the PDF).
- **FR-011**: The feature MUST move, rename, delete or edit no in-scope file; its only new files are under
  `specs/rp-189-docs-lab-inventory-merge/` and `docs/lab/research-review-audit/rp-189/`.
- **FR-012**: No spec file under `specs/` MAY be copied or mirrored into `docs/lab` (one-home rule, owner 2026-12-10
  15:14 EST); the map MUST say that spec folders are outside the 40-document count.
- **FR-013**: The map MUST be written in plain English with no pattern syntax needed to read it (O-18:11).

### Key Entities

- **Inventory row**: one in-scope file with the FR-001 columns.
- **Registration list**: repath.cpp's computed list on the inventory commit.
- **Target**: T1-T11, R1-R8, `engineering`, `owner`, or none (`retire-after-X06`).
- **Folder map rule**: a plain sentence assigning a folder's files to a target and action.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Inventory rows = documented listing count on the named commit (difference 0).
- **SC-002**: 100% of rows have owner, class, target and action; 0 rows with an empty target.
- **SC-003**: 0 protected paths (registered, frozen except a9 Q10-Q14, parked) in the merge or retire lists.
- **SC-004**: Research files after the cut = 19 stated, with the list of the 19; total stated < 40.
- **SC-005**: 0 files moved, renamed, deleted or edited outside the two output folders (checked by `git status`).
- **SC-006**: reviews.md items 21-22 each have a written disposition.

## Assumptions

- a9 (549c5d1ad) is the accepted per-file map for `docs/lab/paper/`; open questions a9 §5 stay with the owner and are
  not decided here.
- Engineering's share of the 40 is taken from the 2026-12-09 decision packet (34 or 35 of 39 with research 19 or 20)
  and from MG-1099; this feature does not count engineering files.
- Owner per-path approval and X06 are needed before any deletion (RP-194); this feature only plans.
