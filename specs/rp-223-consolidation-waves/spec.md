# Feature Specification: Consolidation waves, merge with no deletion (RP-223)

**Feature Directory**: `specs/rp-223-consolidation-waves`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-223 (P2; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"; steer.md 844e3741f). Acceptance (verbatim): "Per wave: list of merged files, reader re-points, 0 broken
links (offline link check), 0 frozen/registered paths touched, parked records byte-identical, 0 PARKED source
(MG-1183 list) in any wave; governance/docs ctest green via build token". Predecessors: RP-189 (the merge map),
RP-234 (renames first), engineering MG-1183, MG-1053/1113 (B17), MG-1099 amendment 002.

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "the repo needs to be easier to read and understand, it shouldnt expect an understanding of regex to
  understand, it should only require english and basic programming skills"

## Context

RP-189 listed every tracked file under `docs/lab/` (outside `docs/lab/engineering/`) and gave each one an action and a
target topic file (`docs/lab/research-review-audit/rp-189/inventory.tsv`, `merge-map.md`). 949 rows have the action
"merge". This feature carries those merges out in small waves. In a wave, each chosen source file's content is copied
into its target topic file, the source file's body is replaced by a single line that points to the target, and every
markdown link to the source in research-owned documents is changed to point to the target. No file is deleted: the
emptied sources stay until RP-194 (the document cut after X06), which needs per-path owner approval.

This run does wave 1 only. Later waves are planned but stay unticked.

**Terms used in this spec**

- **Source**: a research-owned file whose inventory action is "merge".
- **Target**: one of the 19 research files listed in merge-map.md section 3 (for example T5
  `docs/lab/paper/experiments.md`).
- **Pointer line**: the single line that replaces a merged source's body, naming the target and the section the
  content moved to.
- **Reader**: another file that links to or names the source path. A **code reader** is a reader under `src/`,
  `tools/`, `tests/`, `scripts/`, `cmake/` or `.github/`, or a build file.
- **Protected file**: any file that is registered (rp-189/registration-paths.txt), frozen, hash-pinned or parked
  (inventory.tsv `protected_reason`), or in the kept set of `rp-233/allow-list.tsv`.
- **PARKED source**: a file on engineering's MG-1183 parked list (the documentation-system records).
- **Wave list**: the file `docs/lab/research-review-audit/rp-223/wave-N.txt`, one line "source -> target" per source.
- **Wave record**: `docs/lab/research-review-audit/rp-223/wave-N-record.md`, with before and after line counts and the
  readers updated per source.

## Clarifications

### Session 2026-12-10

- Q: Which files may a wave pick? → A: research-owned, class "living", action "merge", zero code readers (inventory
  count and a fixed-string search of code folders both zero), not protected, not PARKED; at most 15 sources and at most
  3 targets per wave.
- Q: Where in the target does merged content go? → A: in one new section at the end of the target, headed
  "Merged from <source path> (RP-223 wave N, 2026-12-10)", so no existing section (and no section that code cites, such
  as experiments.md X6) moves or changes.
- Q: Which readers are updated? → A: markdown links in research-owned documents only. Engineering-owned files,
  protected files, frozen records, `specs/` folders other than this one and dated records in the allow-list kept set are
  left alone; their remaining mentions are listed in the wave record as "not updated (reason)".
- Q: May wording change while merging? → A: yes, only to plain English and to fix relative links for the new location;
  meaning, numbers, dates, commit ids and hashes are kept verbatim.
- Q: What counts as a broken link? → A: a relative markdown link in a changed file whose target path does not exist in
  the working tree, checked offline by reading paths; web links are not checked.
- Q: If a source repeats content already in its target, is it shortened? → A: no; wave 1 copies the whole source
  (lead decision, reversible): removing repeats is left to the RP-224 plain-English pass, so nothing is lost by mistake.
- Q: What exactly is the pointer line? → A: "Merged into [<target file>](<relative link>#<section anchor>) on
  2026-12-10 (RP-223 wave N); history is in git." Nothing else stays in the source.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader finds a topic in one place (Priority: P1)

A reader who knows only English and basic programming opens a target topic file and finds the content that used to be
spread across several small files, under clearly named sections.

**Why this priority**: it is the owner's stated goal (O-18:11) and the reason for the cut toward fewer than 40 documents.

**Independent Test**: open each wave-1 target and confirm each wave-1 source has a "Merged from" section holding its
content; open each source and confirm it is one pointer line.

**Acceptance Scenarios**:

1. **Given** a wave-1 source, **When** the wave is done, **Then** its target holds its content in a "Merged from"
   section and the source body is one pointer line naming that target.
2. **Given** a merged section, **When** it is compared with the source as it was before, **Then** every number, date,
   commit id and hash in the source appears unchanged in the section.

---

### User Story 2 - Links still work (Priority: P1)

A reader who follows a link to a merged source in a research document lands on the target, not on a pointer stub.

**Why this priority**: a merge that leaves readers on stubs or broken paths makes the repository harder to read, not
easier.

**Independent Test**: search research-owned documents for each source path with a fixed-string search; every markdown
link found is either changed to the target or listed in the wave record with a reason.

**Acceptance Scenarios**:

1. **Given** a research-owned, non-protected document linking to a source, **When** the wave is done, **Then** the link
   points to the target.
2. **Given** all files changed in the wave, **When** their relative links are checked offline, **Then** 0 are broken.

---

### User Story 3 - Nothing protected moves (Priority: P1)

The research lead and engineering can trust that a wave never touched a registered, frozen, hash-pinned, parked or
code-read file.

**Why this priority**: those files back recorded evidence and gates; touching one would invalidate records.

**Independent Test**: compare the list of changed files with the protected lists and the code-reader search.

**Acceptance Scenarios**:

1. **Given** the wave's changed files, **When** compared with registration-paths.txt, inventory protected rows and the
   allow-list kept set, **Then** the overlap is empty.
2. **Given** each wave source, **When** code folders are searched for its path, **Then** there are 0 hits.

---

### User Story 4 - Later waves follow the same steps (Priority: P3)

The research lead can run wave 2 and later with the same rules and record format.

**Independent Test**: tasks.md lists later waves as unticked tasks that reuse the wave-1 steps.

**Acceptance Scenarios**:

1. **Given** wave 1 is recorded, **When** a later wave starts, **Then** it uses a new wave-N.txt and wave-N-record.md.

### Edge Cases

- A source links to files relative to its own folder: the copied links are rewritten relative to the target's folder.
- A source is itself referenced by a frozen record or a dated record: that mention is left alone and listed as not
  updated (frozen records are never edited).
- Two sources in one wave link to each other: the links are rewritten to the merged sections in the target.
- A source's folder holds other files that code reads (prompt-kit, songs): only the `.md` source changes; the
  other files are untouched, and code globs that read only `.mgl` files are not affected.
- A target cited by code (experiments.md X6, songwriter-guide.md as a lab source): content is only appended at the end;
  no cited section changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each wave MUST have a wave list with at most 15 sources and at most 3 targets, all drawn from inventory
  rows with owner research, class living, action merge, code_readers 0 and an empty protected_reason.
- **FR-002**: Before a source enters a wave, a fixed-string search of every tracked file (holdout paths excluded) for
  its path MUST find no code reader: no source, header, script (including scripts under `docs/lab/`), build or data
  file that names it, other than frozen archive data.
- **FR-003**: No wave MAY include or edit a protected file, a PARKED source, a registration path, a frozen record,
  anything under `docs/lab/engineering/`, `docs/lab/owner/`, `tools/`, `scripts/`, `src/`, `tests/` or another
  feature's `specs/` folder.
- **FR-004**: Each source's content MUST be appended to its target in one section headed "Merged from <source path>
  (RP-223 wave N, 2026-12-10)", keeping meaning, and keeping numbers, dates, commit ids and hashes verbatim.
- **FR-005**: After the merge, each source body MUST be exactly one pointer line (wording fixed in Clarifications) naming the target and section; the
  source file MUST NOT be deleted.
- **FR-006**: Every markdown link to a source in a research-owned, non-protected, non-frozen document MUST be changed to
  point to the target; each mention not changed MUST be listed in the wave record with its reason.
- **FR-007**: The wave record MUST list, per source, the line counts of source and target before and after, and the
  readers updated.
- **FR-008**: All text written by the wave MUST be plain English with no regex.
- **FR-009**: Relative links in every file changed by the wave MUST resolve offline (0 broken).
- **FR-010**: Later waves MUST stay unticked in tasks.md until the research lead starts them.
- **FR-011**: The governance/docs test run named in the acceptance MUST be run by the research lead through the build
  token before the wave is recorded pass; this agent runs no tests or builds.

### Key Entities

- **Wave list**: path pairs "source -> target".
- **Wave record**: per source: before and after line counts (source and target), readers updated, mentions not updated
  with reasons.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Wave 1 merges 6 sources into 3 targets; 6 of 6 sources are one pointer line; 0 files deleted.
- **SC-002**: 0 changed files appear in registration-paths.txt, inventory protected rows or the allow-list kept set.
- **SC-003**: 0 code readers for every wave-1 source.
- **SC-004**: 0 broken relative links in changed files.
- **SC-005**: 100% of numbers, dates, commit ids and hashes in each source appear in its merged section (spot check of
  every hash and dated line).
- **SC-006**: Every research-owned markdown link to a wave-1 source is re-pointed or listed with a reason (100%).

## Assumptions

- The waves start before engineering's dangling-reader check (MG-1053/MG-1006) is confirmed; the fixed-string code
  search of FR-002 stands in for it in wave 1, and the research lead decides whether to record the wave before that
  check lands (ledger blocker kept as written).
- RP-234 renames have not changed any wave-1 path (the inventory walk commit paths still exist).
- Another agent rewords other files in parallel and skips the wave-1 sources.
- The research lead commits; this agent never commits.
