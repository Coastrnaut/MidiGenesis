# Feature Specification: Shadow Spec Kit projection, then workflow pilot

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1179-mg-1179-shadow-spec-kit-projection-then-workflow-pilot`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1179 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave 1 (shadow) and wave 5 (pilot); research table DV-09;
predecessors MG-1171 and MG-1173). Scope as drafted: "Read-only projection of specs/ read in place at build time (no
copies, MG-1099 amendment 001); later an owner-approved pilot of Spec Kit output changes". Acceptance as drafted:
"projection build leaves specs/ byte-identical and commits no rendered file; pilot runs all eight skills on a planted
feature". Sources: steer.md 11.8.2 DOC-V6, 11.10 Q5 ("A Shadow, then pilot (Rec.)"), read at 3294afcef;
`docs/lab/engineering/backlog.md` DV-09 and note 8; CLAUDE.md Spec Kit section (owner amendments 2026-12-09 and
2026-12-10); `specs/1099-…/amendments/001.md`.

**Core rule**: spec files have one home, `specs/NNN-…`. The manual reads them in place at build time; rendered output
stays in the build folder and is never committed; no spec file is copied or mirrored elsewhere. The eight Spec Kit skills
and the canonical folders stay unchanged in the shadow part. Any change to what Spec Kit writes is the pilot part, and it
starts only after a separate owner amendment (11.10 Q5); this feature does not grant it.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: How does the manual show a spec file without copying it? → A: A read-only `projection` step of
  `manual/_env/docs.py` writes, under `build/docs-inputs/specs-pages/` only, one small page per folder that includes the
  folder's files by their path under `specs/` (the files are read where they are at build time). The build folder is
  never committed; nothing is written under `manual/` or `specs/`.
- Q: How is "specs/ byte-identical" checked? → A: A `specs-guard` step of `manual/_env/docs.py` writes the SHA-256 of
  every tracked file under `specs/` to `build/docs-inputs/specs-hashes.txt` before the build and compares after it; any
  difference, added or missing file fails with `specs-changed` naming the file. The docs job (MG-1173) runs it around
  its build.
- Q: What counts as a committed copy of a spec file? → A: Any tracked file outside `specs/` whose SHA-256 equals that of
  a tracked spec file of at least 200 bytes (smaller files, such as empty templates, are skipped); it fails with
  `spec-copy` naming both paths. Paths holding `holdout` are never listed.
- Q: Which folders get projected pages, and how fast must it be? → A: Every folder under `specs/` tracked by git (about
  1,200 today); the projection step finishes in under 60 seconds and the guard in under 30 seconds on the docs runner.
- Q: Where is the owner's pilot amendment recorded and how is it checked? → A: As `amendments/NNN.md` in this feature's
  folder, quoting the owner's words and time, the output change and the planted feature folder name; a `pilot-check`
  step of `manual/_env/docs.py` refuses with `pilot-unapproved` when no such file names the planted folder. Writing that
  file needs the owner's words; this feature never writes it.

## User Scenarios & Testing *(mandatory)*

The users are engineers and reviewers reading a feature's spec, plan and tasks inside the manual next to its needs,
requirements and tests; the lead, who must be sure the manual never changes the canonical folders; and the owner, who
decides on the pilot.

### User Story 1 - Specs appear in the manual without being copied (Priority: P1)

The docs build shows each `specs/NNN-…` folder's spec, plan, tasks and checklists as manual pages, reading the files
where they are. After the build, `specs/` is byte-identical and no rendered or projected file is committed.

**Why this priority**: it is the drafted acceptance and the one-home rule.

**Independent Test**: record a content hash of every file under `specs/`, run the docs build, compare: equal; `git status`
shows nothing new outside the build folder.

**Acceptance Scenarios**:

1. **Given** the repository, **When** the docs build runs, **Then** every file under `specs/` has the same bytes as before.
2. **Given** a finished build, **When** `git status` runs, **Then** no new or changed file exists outside the build folder.
3. **Given** a change that adds a committed copy of a spec file anywhere outside `specs/`, **When** the docs job runs,
   **Then** it fails naming the copy.

---

### User Story 2 - Projected pages link to the traceability records (Priority: P2)

A projected spec page shows the feature's MG id, its ledger status (read-only, MG-1175), and links from each obligation
(FR or SC id) to its disposition row and `req` record when one exists (MG-1177).

**Why this priority**: it is what makes the shadow useful beyond a plain listing; it adds no new authored text.

**Independent Test**: a projected page for a pilot folder shows its obligations with links that resolve.

**Acceptance Scenarios**:

1. **Given** a pilot folder with dispositions, **When** its page is built, **Then** each FR and SC id links to its row.
2. **Given** a folder outside the pilot, **When** its page is built, **Then** it shows the files only, with no invented links.

---

### User Story 3 - An owner-approved workflow pilot on a planted feature (Priority: P3)

Only after a separate owner amendment, a pilot runs the eight skills (specify, clarify, plan, checklist, tasks,
analyze, implement, converge) on one planted feature with the amended output (for example, writing `req` records),
covering bind, checklists, analyze, converge, gate and rollback, and then is rolled back or kept as the owner decides.

**Why this priority**: it is the later stage; it cannot start without the owner's amendment.

**Independent Test**: without a recorded amendment, the pilot's entry check refuses to start; with one, the planted feature
completes all eight skills and its rollback restores the earlier state.

**Acceptance Scenarios**:

1. **Given** no recorded owner amendment, **When** someone starts the pilot, **Then** it refuses and names the missing
   amendment.
2. **Given** a recorded amendment, **When** the pilot runs on the planted feature, **Then** all eight skills complete, a
   gate runs, and a rollback commit restores `specs/` and the skills to their earlier bytes.
3. **Given** the pilot ran, **When** a reader looks for its record, **Then** nothing was deleted and the result is written
   as a decision record.

### Edge Cases

- A spec folder with a non-standard file (amendments, contracts, research): projected as-is, read in place.
- A spec folder whose name holds `holdout` or any holdout path: never read.
- A large spec tree (more than 1,000 folders): every tracked folder is still projected within the FR-003 time bound;
  pages are written only under the build folder, never beside the spec files.
- A gated feature's spec folder: read only; never edited (CLAUDE.md "never edit a gated feature's specs/ folder").
- The pilot's planted feature lives in its own temporary folder named in the amendment and is removed by the rollback,
  never mixed with real features.
- An attempt to make the projection writable (for example a build option that writes into `specs/`) fails the docs job.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The docs build MUST read `specs/` in place and MUST NOT write, move, rename or delete any file under it; the
  `specs-guard` step MUST compare the SHA-256 of every tracked file under `specs/` before and after the build and fail
  with `specs-changed` on any difference, added or missing file.
- **FR-002**: No projected or rendered file MUST be committed: projected pages are written only under
  `build/docs-inputs/specs-pages/` and rendered output only under the build folder; the docs job MUST fail with
  `spec-copy` when a tracked file outside `specs/` has the same SHA-256 as a tracked spec file of at least 200 bytes.
- **FR-003**: The projection MUST show, for every tracked folder under `specs/` and within 60 seconds, the spec, plan, tasks, checklists, amendments and any other
  Markdown file in the folder, under the folder's own name and MG id.
- **FR-004**: For pilot folders (those listed in `manual/requirements/pilot-folders.txt`, MG-1177), each FR and SC id MUST link to its disposition row and `req` record (MG-1177) when one
  exists; folders outside the pilot show no traceability links.
- **FR-005**: Each projected page MUST show the feature's ledger status read-only (MG-1175 adapter); the projection never
  writes the ledger.
- **FR-006**: The eight Spec Kit skills (`.claude/skills/speckit-*`), their templates and scripts, and `.specify/` MUST
  stay unchanged by the shadow part; the `specs-guard` hash list also covers these paths, and any difference fails with
  `specs-changed`.
- **FR-007**: The pilot MUST NOT start without an owner amendment file `amendments/NNN.md` in this feature's folder that
  quotes the owner's words and time and names the output change and the planted feature folder; the `pilot-check` step
  MUST refuse with `pilot-unapproved` otherwise. This feature never writes that file.
- **FR-008**: The pilot MUST run all eight skills on one planted feature, cover bind, checklists, analyze, converge, gate
  and rollback, record its result as a `decision` record, and delete no record; its rollback commit MUST restore
  `specs/`, `.specify/` and the skill files to the hash list taken before the pilot (shown by `specs-guard --after`
  against that list), and remove the planted folder.
- **FR-009**: Paths holding `holdout` MUST NOT be read; the projection reads only the inputs on the docs input allowlist
  (MG-1173); no step builds the product, runs CTest, calls a provider or writes a ledger.
- **FR-010**: The feature MUST ship 3 planted fixtures, each failing with one named finding: a build that writes into
  `specs/` (`specs-changed`), a committed copy of a spec file (`spec-copy`), a pilot started without an amendment
  (`pilot-unapproved`).

### Key Entities

- **Projected page**: a manual page built at build time from one spec folder, never committed.
- **Specs hash list**: the content hashes of every file under `specs/`, taken before and after a build.
- **Owner amendment**: the recorded decision that allows a pilot, naming the output change and the planted feature.
- **Planted feature**: a temporary feature used only by the pilot and removed by its rollback.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a docs build, 100% of files under `specs/` have unchanged bytes.
- **SC-002**: 0 projected or rendered files are committed after a build.
- **SC-003**: 100% of tracked spec folders appear as projected pages.
- **SC-004**: Without an amendment the pilot starts 0 times; with one, 8 of 8 skills complete on the planted feature and
  the rollback restores the earlier bytes.
- **SC-005**: Each of the 3 planted fixtures fails with its named finding.

## Assumptions

- Parked: the shadow starts after rc.2 and the owner's unpark (wave 1); the pilot starts in wave 5 only after the owner's
  amendment.
- Predecessors MG-1171 (metamodel, rule check), MG-1173 (docs job and input allowlist); MG-1175 and MG-1177 supply the
  ledger status and dispositions shown on pilot pages.
- The constitution's canonical-folder rule is reviewed when the pilot amendment is made, not by this feature.
