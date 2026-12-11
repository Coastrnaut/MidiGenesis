# Feature Specification: Remove rounds 1 - inventory and frozen allow-list (RP-233)

**Feature Directory**: `specs/rp-233-remove-rounds-1-inventory`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-233 (docs/lab/paper/ledger.json, bound 2026-12-10 from alloc-research.md, owner 18:05 EST
"Draft and bind tonight"). Description block b147 (`docs/lab/research-review-audit/agents-1210b/b147-specify-inputs.md`,
RP-233). Prior wording plan: `docs/lab/research-review-audit/agents-1210b/b103/part-3-rounds-to-backlog.md` (6470ba5b5).
File walk and file classes: RP-189 (`docs/lab/research-review-audit/rp-189/inventory.tsv`).

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "we need to make sure we have captured all the refacotinrg and simplification requirements for the code
  and documentation. the repo needs to be easier to read and understand, it shouldnt expect an understanding of regex to
  understand, it should only require english and basic programming skills"
- **O-18:14**: "its needs to remove all mentions of rounds and things from tests and source code and documentation. we
  dont work in rounds anymore, its just current engineering work and the feature backlog, that is a big part of the
  refactor and simplification"
- **O-18:15**: "All live files; frozen kept (Rec.)"
- **O-18:22**: "Keep them, allow-listed (Rec.)": the literature review-round files and the repath-protected
  `docs/lab/round6` files are kept and allow-listed.

For RP-233..237, O-18:14 and O-18:15 supersede steer §4's "no folder renames" sentence (alloc-research.md §0). This
feature renames and rewords nothing; it only finds and classifies.

## Context

The owner wants every live mention of rounds removed from tests, source and documentation, while frozen records keep
their names. Before any rename (RP-234) or rewording (RP-195, RP-235), research needs one list of every match in its
files, each marked live (to change later) or kept (with a reason), and an allow-list that engineering's check (B25/B27)
can read so that kept matches never fail it. The baseline count in the allocation (git-tracked, holdout never walked) is
285 paths, 925 files / 32,822 lines of text, 129 Python files / 2,915 lines; this feature recounts on its own commit
and explains any difference.

**Terms used in this spec**

- **Round term**: one of the words in the term list `terms.txt` (one word per line): `round`, `rounds`, `round0` to
  `round20`, `r5`, `r6`, `r7`, `r8`, matched as whole words, ignoring upper or lower case. "Whole word" means the letters
  are not joined to other letters, digits or underscores (so `around` and `r6_stats` are not matches; `Round 6`,
  `round6/`, `R6-230` and `review-round15` are).
- **In-scope file**: a row of the RP-189 inventory (tracked file under `docs/lab/` outside `docs/lab/engineering/`, holdout
  excluded). **Research Python** is the in-scope `.py` files.
- **Match**: one line of an in-scope file containing a round term (text match), or an in-scope path containing a round
  term (path match).
- **Class** of a match: `live` (to be renamed or reworded by RP-234/235) or `kept` (stays, with a reason), or
  `other-meaning` (the word does not mean a work round: Python `round(`, "round trip", "round-robin", a literature
  "review round").
- **Reason** (for kept or other-meaning): `registration` (repath.cpp rule), `frozen-json-named` (named in a tracked
  `*frozen.json`), `hash-pin` (a9 §2.1 Q3-Q15), `dated-record` (RP-189 class dated-record), `deviations` (deviations.md
  or deviation-log.md), `gated-spec` (the path is named in a gated `specs/` folder, so moving it stales a gated record),
  `frozen-name` (the match is part of
  the name of a kept path, for example `round6/experiments-r6.md`), `literature-review-round`, `python-round`,
  `english-round`, `this-inventory` (RP-189/RP-233 outputs), `parked` (owner 18:19 parked record). The acceptance's "paper pin" reason is recorded as
  `hash-pin` (paper files pinned by sha256 or held at the paper pin, a9 §2.1), so no separate value is needed.
- **Allow-list**: a plain tab-separated file of kept entries `kind value reason`, kind = `file`, `folder` or `name`, read
  by engineering's B25/B27 check.

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: How is "match" defined without asking readers to know pattern syntax? → A: a plain word list (`terms.txt`) and
  whole-word, any-case matching; the recount command uses fixed words only (no pattern syntax).
- Q: Are dated review and audit records live or kept? → A: kept (`dated-record`): rewording a dated record would change
  what it recorded (O-18:15 "frozen kept"); they retire whole after X06 (RP-194), not reworded.
- Q: What about a live document that names a frozen path (for example `round6/experiments-r6.md`)? → A: the line is
  `kept` with reason `frozen-name`; the allow-list carries the name entry so the check accepts that name anywhere.
- Q: Which "research Python" is in scope? → A: the in-scope `.py` files under `docs/lab/`. `scripts/experiments/` and
  tests are engineering's (B27), outside this inventory.
- Q: Are the literature review-round files counted as live? → A: no; owner 18:22 keeps them allow-listed (reason
  `literature-review-round`), counted and listed by path.
- Q: When is a path `gated-spec`? → A: when its full repository path appears in any tracked file under `specs/` whose
  folder is an MG feature (`specs/NNN-mg-*`); applies to path matches only (renaming such a path would stale a gated
  record). Text lines are not `gated-spec`.
- Q: When several reasons apply, which one is written? → A: the first in this order: registration, frozen-json-named,
  hash-pin, deviations, this-inventory, parked, dated-record, literature-review-round, gated-spec, frozen-name, python-round,
  english-round. One reason per row keeps the table readable; the order is listed in the README.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every match classified (Priority: P1)

The research lead needs a table of every round-term match in research files, each with class and reason, to plan the
rename and reword waves.

**Independent Test**: rerun the documented recount on the same commit; the number of text matches and path matches
equals the TSV's row counts by kind.

**Acceptance Scenarios**:

1. **Given** the walk commit, **When** the recount command is rerun, **Then** its text-line count and path count equal
   the inventory's `text` and `path` row counts.
2. **Given** any row, **When** it is read, **Then** it has path, line (0 for a path match), term, class, reason; reason
   is empty only for `live` rows.
3. **Given** a row in a registered, frozen or parked file, **When** it is read, **Then** its class is `kept`.

### User Story 2 - Allow-list for engineering's check (Priority: P1)

Engineering's B25/B27 check needs a file listing what may keep a round term, so it fails only on live uses.

**Independent Test**: every `kept` and `other-meaning` row is covered by an allow-list entry (file, folder or name) or by
the other-meaning rule; every allow-list entry has a reason.

**Acceptance Scenarios**:

1. **Given** the allow-list, **When** each entry is read, **Then** it has kind, value and one of the defined reasons.
2. **Given** the literature review-round files and `docs/lab/round6/experiments-r6.md`, **When** the allow-list is
   searched, **Then** each is covered (owner 18:22).
3. **Given** the TSV's live rows, **When** the allow-list is applied, **Then** no live row is covered.

### User Story 3 - Reproducible recount (Priority: P2)

Anyone can recount with one documented command, using English and basic shell only.

**Independent Test**: the README gives one command line; running it prints the counts named in the README.

**Acceptance Scenarios**:

1. **Given** the README, **When** the command is copied and run from the repository root, **Then** it lists no holdout
   path and prints the text and path counts.

### Edge Cases

- `round` in another meaning (Python `round(`, "round trip", "round-robin", "round number") → `other-meaning`.
- Names joined with underscores (`r6_metric`, `round6_plan`) are not whole-word matches; the README states this limit and
  gives their count from a second, plain substring listing (`r6_`, `r7_`, `r8_`, `round6_`, `round7_`, `round8_`) for
  information.
- The inventory's own outputs contain round terms; they are excluded from the recount and allow-listed as
  `this-inventory`.
- A file added after the walk commit is out of this inventory; the next recount includes it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The term list MUST be a plain file of whole words, one per line (`round`, `rounds`, `round0`..`round20`,
  `r5`..`r8`).
- **FR-002**: The inventory MUST list every text match and every path match in the RP-189 in-scope files, as TSV columns
  `path line kind term class reason`, kind = `text` or `path`.
- **FR-003**: Every match in a file whose RP-189 class is registered, frozen or parked, or whose path is named in a
  tracked `*frozen.json`, MUST be `kept` with that reason.
- **FR-004**: Every match in a dated-record file MUST be `kept` (`dated-record`); literature review-round matches
  `kept` (`literature-review-round`).
- **FR-005**: Matches that are part of a kept path's name MUST be `kept` (`frozen-name`) wherever they occur.
- **FR-006**: Matches meaning something other than a work round MUST be `other-meaning` with reason `python-round` or
  `english-round`.
- **FR-007**: All other matches MUST be `live` with an empty reason.
- **FR-008**: The allow-list MUST list every kept file, folder and name with its reason, and MUST NOT cover any live row.
- **FR-009**: The README MUST give one recount command line with fixed words only, the counts it prints on the walk
  commit, and the comparison with the allocation baseline (285 paths, 925 files / 32,822 lines, 129 Python files / 2,915
  lines) with reasons for any difference.
- **FR-010**: `tools/ledger/repath.cpp` and every `*frozen.json` MUST be read only; the feature renames, rewords, moves or
  deletes nothing.
- **FR-011**: Every command MUST exclude the holdout path (pathspec exclusion; nothing under it is opened).

### Key Entities

- **Match row**: path, line, kind, term, class, reason.
- **Allow-list entry**: kind, value, reason.
- **Term list**: the plain word list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of matches classified; 0 rows with an unknown class.
- **SC-002**: Recount on the walk commit equals TSV counts (difference 0 for text lines and paths).
- **SC-003**: 0 live rows covered by the allow-list; 0 kept rows not covered.
- **SC-004**: 0 diffs to repath.cpp, frozen.json files or any existing file (only new files in the two output folders).
- **SC-005**: README readable without pattern syntax: the recount uses only fixed words.

## Assumptions

- RP-189's inventory (same session, walk commit named in its header) is the file list and class source.
- Engineering's B25/B27 check will read the allow-list format defined here; engineering may extend it for code paths.
- Words outside the term list (for example "Round Robin" in titles of sources) are not counted.
