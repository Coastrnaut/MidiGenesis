# Feature Specification: Stale references and readable research code and docs (cleanup lane D)

**Feature Directory**: `specs/rp-288-stale-refs-readability`
**Created**: 2026-12-12
**Status**: Draft
**Input**: Research cleanup lane D (owner direction 2026-12-12: cleanup and technical debt come first). Items RP-288,
RP-291, RP-225, RP-325, RP-326, RP-226, RP-708, RP-330 of `docs/lab/paper/ledger.json` (findings decoded through the
ledger's `split.src` legend).

## Clarifications

### Session 2026-12-12

Autonomous lane: each answer is the recommended default, recorded as a reversible research decision.

- Q: How is RP-291's "then the id map deleted" closed when the RP-187 map lived outside the repository? → A: Verify that
  every commit-like id in the research frozen files resolves; deleting the external map is an engineering ask, not a
  research edit.
- Q: Which research scripts may be edited now, given RP-225's blockers for b56, b95 and b104? → A: Only scripts that
  are eligible in the RP-225 census, need no binary or network, and whose before and after outputs can be compared on
  their own committed inputs; any blocked by a running study stay listed with the blocker.
- Q: Where do RP-708's song folders live, given `out/` is not tracked? → A: In the private results repository
  (`C:/GIT/MidiGenesis-out/rc1/offline`). The proposal starts from the tracked record `b23-song-keeping-check.md`,
  takes read-only folder listings and `.mid` counts there (no file content opened, no path containing "holdout"
  listed), and counts readers in the tracked files of both repositories.
- Q: Is `citations.py` (RP-325 finding) edited here? → A: Only if it is under a research path and not on the C++ port
  list; otherwise it becomes an engineering ask.

## Item acceptance (verbatim from the ledger)

- **RP-288**: "Every such line is classified; run-instructions point to successors; records unchanged, verified
  byte-identical against a pinned commit."
- **RP-291**: "Every research-owned id is re-pointed through the map, recorded hashes refreshed, then the id map deleted."
- **RP-225**: "Each changed script gives byte-identical output on its existing fixtures before and after; a readability
  checklist passes per file; 0 frozen/registered tool diffs; 0 diffs to repath.cpp-listed paths; 0 edits to a tool on
  the C++ port list; still stdlib, run with `python -I`".
- **RP-325**: "Census of 110 .py files (31,345 lines); rewrites prove byte-identical outputs; a script is deleted only
  after a committed identical rerun of its C++ replacement; citations.py fallback removed."
- **RP-326**: "Every pattern and regex call listed with file:line and disposition; live ones replaced; counts described
  in plain words first, commands optional."
- **RP-226**: "Findings table per file with line refs, proposed change and an equivalence test; handed to engineering
  as input to MG-1170 (B14)".
- **RP-708**: "Every rc1/offline song folder has songs/index.csv with path and sha256 for each .mid."
- **RP-330**: "Only byte-identical files with no hash pin, registration path, manifest name, gated-spec or ledger
  citation, code reader or parked status move; move table of 539 records."

## Terms

- **Living doc**: a research-owned document (under `docs/lab`, outside `docs/lab/engineering/`) that tells a present
  reader what exists or what to do: guides, READMEs, reference pages, maps that are still inputs to current work.
- **Record**: a dated or frozen document (audit outputs, inventories, review logs, dated reports, frozen experiment
  text, the paper's statements about a pinned build). Records are never rewritten.
- **Stale reference**: a path that does not exist on `origin/main`, or a commit id that does not resolve to a commit.
- **Run-instruction**: text written as a step for a future reader (a command, a usage line, "run X", "see file X").
- **Engineering ask**: a written request to the engineering session with file:line, the change and an acceptance test.
- **Research path**: `docs/lab/**` except `docs/lab/engineering/**`, `docs/lab/owner/**` and any path holding the word
  "holdout"; `specs/rp-288-stale-refs-readability/` for this feature's own files.

## User Scenarios & Testing

### User Story 1 - A reader follows a living research doc without hitting a missing file (Priority: P1)

A person with basic programming skills opens a research guide or reference page and follows a path it names.

**Acceptance Scenarios**:

1. **Given** a living doc names a path missing on main, **When** the lane finishes, **Then** the line names the current
   path, or a dated note next to it names the current path.
2. **Given** a record names a missing path, **When** the lane finishes, **Then** the record is byte-identical to its
   committed version and the line is listed as history in the classification table.

### User Story 2 - Commit ids in research frozen text resolve (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the research frozen files named by RP-187, **When** each commit-like id in them is checked, **Then** it
   resolves to a commit reachable from main, or is listed with its reason.

### User Story 3 - Research Python is readable and its behaviour unchanged (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an eligible research script with a small readability problem, **When** it is edited, **Then** running it
   on its own inputs before and after gives byte-identical output.
2. **Given** a script that needs a product binary or the network, **When** the lane runs, **Then** it is listed and
   not edited.

### User Story 4 - Engineering receives clear asks for files research may not edit (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a readability or stale-reference problem in `scripts/experiments/` or another engineering path, **When**
   the lane finishes, **Then** an ask lists file:line, the change and an acceptance test.

### User Story 5 - Owners can decide two folder moves from one table each (Priority: P3)

**Acceptance Scenarios**:

1. **Given** RP-330 and RP-708, **When** the lane finishes, **Then** each has a proposed layout and a move list where
   every path carries its reader count, and nothing is moved.

### Edge Cases

- A path in a table cell that a product check reads (for example the guide fact checks): only free-text cells are
  edited, never checked headings, ids or required names.
- Paths that are gitignored by design (`.autonomy/evidence`, `docs/lab/pdf`) are not stale.
- Placeholder or pattern paths (`library_vN.txt`, `specs/rp-*`, `src/gui/generator_browser.*`) and MCP method names
  (`tools/list`, `tools/call`) are not stale.
- A relative path that resolves from the doc's own folder is not stale.
- A hex token that is a content hash prefix, a DOI number or a blob/tree id is not a commit id.
- A file whose bytes are recorded by a hash in an inventory record: the record states what was read at its time, so
  the edit is allowed when no product check re-hashes the live file.

## Requirements

### Functional Requirements

- **FR-001**: The lane MUST scan every tracked `.md` file in research paths for stale references and write the result
  count by folder and by class (living fix, record kept, false positive).
- **FR-002**: Each stale reference in a living doc MUST be fixed to the current path or given a dated note.
- **FR-003**: Records, frozen files and these protected paths MUST stay byte-identical to the base commit 130dbf97c:
  `docs/lab/paper/ledger.json`, `CLAUDE.md`, `frozen.json`, `multiplicity_registry.json`, `experiments-r6.md`,
  `claim-table-rules.md`, `docs/lab/paper/v2/decision-rules.md`, `docs/lab/paper/preregistration.json`,
  `docs/lab/round6/prompts.md`, `docs/lab/paper/deviations.md`, `tools/**`, `scripts/**`, `src/**`, `tests/**`,
  `steer.md`, every `codex-wave-*` and `codex-exchange-*` file, `docs/lab/owner/**` and `.specify/feature.json`.
- **FR-003a**: No path containing "holdout" is opened, listed or searched; every listing and search filters it out.
- **FR-004**: The lane MUST check every commit-like id in the RP-187 frozen research files and report resolved,
  unreachable and non-commit counts.
- **FR-005**: The lane MUST list readability problems of research Python under `docs/lab` (length, regex, unclear
  names) from the RP-225 census and fix only small ones whose output can be compared byte for byte with `python -I`.
- **FR-006**: The lane MUST list every regex call in the research Python it touches, and every typed pattern in the
  living docs it touches, with a disposition (replaced, engineering ask, frozen, left with reason).
- **FR-007**: The lane MUST write engineering asks for `scripts/experiments/` (RP-226) and for every other problem
  outside research paths, each with file:line, change and acceptance.
- **FR-008**: The lane MUST write, for RP-330 and RP-708, a proposed folder layout and a move list with the reader
  count of each path, and MUST NOT move any file.
- **FR-009**: The lane MUST propose a status for each of the eight items in `status.md`.
- **FR-010**: New text MUST be plain English that needs no regex knowledge; counts are stated in words first.

### Key Entities

- **Stale-reference row**: file, line, kind (path or commit), token, class, action.
- **Script row**: script, lines, problems, action, equivalence result.
- **Move row**: old path, new path, readers (count and kinds), eligible or not with reason.
- **Engineering ask**: id, file:line, change, acceptance.

## Success Criteria

- **SC-001**: 0 stale references remain in living docs touched by the scan, outside lines listed as history.
- **SC-002**: 0 bytes changed in records, frozen files and protected paths (checked with a diff against base 130dbf97c).
- **SC-003**: Every edited script gives byte-identical output (written files and printed lines) before and after on
  its own inputs, run with `python -I`; a script whose run needs a product binary or the network is not edited.
- **SC-004**: 100% of engineering asks carry file:line, change and acceptance.
- **SC-005**: 0 files moved; each move list row has a reader count.
- **SC-006**: All eight items have a proposed status with evidence.

## Assumptions

- `origin/main` as fetched locally (6ffe60140, 2026-12-12) is the reference for "exists on main".
- `docs/lab/reference/**` is research-owned by path (it is under `docs/lab`, outside engineering) and counts as living.
- The RP-187 id map lived outside the repository; the in-repo `id-map.json` under engineering is a different map (MG
  ids) and is not touched.
- No sub-agents, builds, build tokens, product binaries, paid calls or pushes; one local branch `research/clean-d`.
