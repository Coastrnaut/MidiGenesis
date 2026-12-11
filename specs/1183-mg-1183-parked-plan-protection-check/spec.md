# Feature Specification: Parked-plan protection check

**Feature Branch**: `round8/specs-s6` (spec folder `specs/1183-mg-1183-parked-plan-protection-check`)

**Created**: 2026-12-10

**Status**: Draft (PARKED row: the check is a guard that applies now; specify and clarify only in batch S6)

**Input**: MG-1183 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md, section G; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave "now (guard)"; batch S6; predecessor MG-1099).
Scope as drafted: "A check that the parked plan sources (steer 3294afcef section 11 text via commit, backlog.md DV rows,
amendments/002, these spec folders) stay present and are never in a delete/archive list of MG-1112..1126 waves."
Acceptance as drafted: `docs.parked_plan_protected`: planted deletion of a parked source in a wave list fails. Owner
basis: PM session 2026-12-10 18:11 EST ("i want to add sphinx and new requiresments and spec kit retirement after the
next release candidate ... so its parked in the backlog. not to be delted during the documentation restructure");
confirmed in the lead session, "Yes, add it"; carried in CLAUDE.md. Companion: MG-1099 amendment 002 (the parked
documentation plan is protected; never deleted or archived by MG-1112..1126), whose acceptance is this check.

**Core rule**: parked records are never deleted. This feature only protects; it never moves, renames, archives or
deletes anything.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions. Parked records are
never deleted.

- Q: Where is the protected list kept and what program runs the check? → A: One plain text file
  `tests/docs/parked_plan/protected.tsv` (`path<TAB>kind<TAB>reason<TAB>feature` per line; the steer source as
  `3294afcef:docs/lab/engineering/steer.md` with kind `commit-section` and the section number), read by a new
  `parked-plan` subcommand of the existing Qt-free C++ repository checker (`mg_repo_check parked-plan --root DIR`),
  registered as `docs.parked_plan_protected` with a negative companion `docs.parked_plan_protected_negative` over planted
  trees under `tests/docs/parked_plan/planted/`.
- Q: How does the check know an entry was removed from the protected list? → A: A fixed delivery set (every row at
  delivery) is kept in `tests/docs/parked_plan/delivery-set.txt`; each of its paths must stay in `protected.tsv` unless
  `tests/docs/parked_plan/unparked.tsv` names it with the owner's words, time (EST) and session. Without such a row a
  missing entry fails. Removing a row from `delivery-set.txt` itself is caught by the same check through its own entry
  for that file.
- Q: When must the check be in place, given its row is parked until rc.2? → A: The check must land and pass before the
  first MG-1112..MG-1126 wave list is applied (those features are parked too), whichever comes first; until then MG-1099
  amendment 002 states the rule and the lead reviews every wave or disposition list by hand against it.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead and the PM, who run the documentation restructure waves (MG-1112..1126) while the
documentation plan is parked, and the owner, who must find the parked plan intact when it is unparked after rc.2.

### User Story 1 - A wave that would delete a parked source is refused (Priority: P1)

When a restructure wave list (retire, merge, move or archive) names any parked source, the check fails before the wave
can land, naming the wave file, the row and the protected source.

**Why this priority**: This is the owner's rule; a deleted parked record cannot be recovered by a later wave.

**Independent Test**: plant a wave list with one row that retires a parked spec folder; the check fails; remove the row;
it passes.

**Acceptance Scenarios**:

1. **Given** a planted wave list that retires `docs/lab/engineering/backlog.md`, **When** `docs.parked_plan_protected`
   runs, **Then** it fails and names the wave file, the row and the protected path.
2. **Given** a planted wave list that merges or moves a parked spec folder (or any file inside it), **When** the check
   runs, **Then** it fails the same way.
3. **Given** the real wave lists and disposition lists at delivery, **When** the check runs, **Then** it passes.

---

### User Story 2 - The parked sources stay present (Priority: P1)

Every parked source on the protected list exists in the head tree; the steer text is checked through its commit, so it
stays readable even if the live steer.md changes.

**Why this priority**: A source removed outside a wave (a plain commit) must also be caught.

**Independent Test**: delete a protected path in a planted tree; the check fails naming it.

**Acceptance Scenarios**:

1. **Given** the head tree, **When** the check runs, **Then** each protected path exists and each parked spec folder
   holds its `spec.md`.
2. **Given** a planted tree with one protected path removed, **When** the check runs, **Then** it fails naming the path.
3. **Given** the steer section 11 source, **When** the check runs, **Then** commit 3294afcef is reachable and the
   section 11 text is readable from it; an unreachable commit fails the check.
4. **Given** `docs/lab/engineering/backlog.md`, **When** the check runs, **Then** its DV rows (DV-01..DV-12) are present (FR-003 rule).

---

### User Story 3 - The protected list is plain and complete (Priority: P2)

The lead keeps one plain list of protected sources; adding a newly parked item is one line, and no entry is ever removed
while the plan is parked.

**Why this priority**: Keeps the guard maintainable; the first passing run needs only the initial list.

**Independent Test**: compare the list with the ledger: every id in the parked phase has its spec folder on the list.

**Acceptance Scenarios**:

1. **Given** the ledger, **When** the check runs, **Then** every feature whose phase is the parked documentation phase,
   plus MG-1086, MG-1099, MG-1100 and MG-1112..MG-1126, has its spec folder on the protected list; a missing one fails.
2. **Given** a tree where an entry of the delivery set is missing from the protected list and no `unparked.tsv` row
   names it, **When** the check runs, **Then** it fails (the list only grows while parked).

### Edge Cases

- A wave row that names a parent folder of a parked source (for example `specs/` or `docs/lab/engineering/`) counts as
  touching the source and fails.
- A wave row that edits a parked source in place (a reader re-point inside it) is allowed only if the row's disposition
  is not retire, merge, move or archive; the path must still exist afterwards.
- A parked feature whose spec folder is not created yet (no bind): the list names it by id; its folder joins the list at
  bind.
- Unparking (owner action after rc.2): rows may then be removed from the list only in a commit that names the owner's
  words; until then removal fails.
- The check reads only tracked files and git objects; it never reads `out/r6-holdout`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold one protected-source list (`tests/docs/parked_plan/protected.tsv`) naming every
  parked source: the steer section 11 text
  (by commit 3294afcef and path), `docs/lab/engineering/backlog.md` with its DV rows, MG-1099 amendment 002, and the spec
  folders of MG-1086, MG-1099, MG-1100, MG-1112..MG-1126 and MG-1171..MG-1183. Spec folders are named in full
  (`specs/NNNN-mg-NNNN-<slug>`), never by number alone, because some numbers hold two folders (1112-1116); a parked id
  whose folder does not exist yet is listed as `id:MG-NNNN` and its folder replaces that row at bind.
- **FR-002**: CTest `docs.parked_plan_protected` MUST fail when any wave list or disposition list of MG-1112..MG-1126
  gives a protected source (or a parent folder of one) one of the dispositions `retire`, `merge`, `move` or `archive`
  (exact words). A wave path P touches a protected path Q when Q equals P or Q starts with P followed by `/`. Any other
  disposition (for example an in-place reader re-point) is allowed when the path still exists afterwards. When no wave
  list exists yet, there are zero rows to check and this rule passes.
- **FR-003**: The check MUST fail when a protected path is missing from the head tree, when a protected spec folder has
  no `spec.md`, when commit 3294afcef is
  unreachable or its `docs/lab/engineering/steer.md` has no line starting `## 11`, or when backlog.md holds neither the
  range `DV-01..DV-12` nor each handle `DV-01` to `DV-12` (either form counts as 12 of 12 DV handles).
- **FR-004**: The check MUST fail when a parked-phase ledger feature (its `phase` field starts with
  `Parked documentation`) has neither its spec folder nor its `id:MG-NNNN` row on the protected list, or has a spec
  folder while the list still holds only its `id:` row.
- **FR-005**: The check MUST fail when a path of the delivery set (`tests/docs/parked_plan/delivery-set.txt`) is missing
  from the protected list, unless `tests/docs/parked_plan/unparked.tsv` names it with the owner's words, time (EST) and
  session.
- **FR-006**: Every failure MUST name the file, the row (if any) and the protected source in plain words.
- **FR-007**: The check MUST include planted negative cases (a wave row retiring a parked source, a missing protected
  path, a missing list entry) that are expected to fail.
- **FR-008**: The feature MUST NOT delete, move, rename or archive any file, and MUST NOT edit any gated spec folder;
  it adds only the list, the check and its fixtures.
- **FR-009**: The check MUST use plain string steps (no regular expressions), per the owner's readability rule.
- **FR-010**: The check MUST land and pass before the first MG-1112..MG-1126 wave or disposition list is applied; until
  then the lead reviews each such list by hand against MG-1099 amendment 002.
- **FR-011**: The check MUST exit 0 with no findings, 1 with findings and 2 on a bad option or an unreadable list file,
  MUST finish in under 10 seconds, and MUST read only tracked files and git objects (never `out/r6-holdout`).

### Key Entities

- **Protected source**: path (or commit plus path for the steer text), kind (file, folder, row set), reason, the feature
  that protects it.
- **Wave list**: a MG-1112..1126 list of paths with dispositions (format of MG-1125 FR-002).
- **Finding**: file, row, protected source, plain message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 protected sources appear with a retire, merge, move or archive disposition in any wave or disposition
  list at delivery.
- **SC-002**: 100% of protected paths exist in the head tree and 12 of 12 DV handles are present (FR-003).
- **SC-003**: Each of the 3 planted negative cases fails the check with the planted file named.
- **SC-004**: When the plan is unparked after rc.2, every parked source listed at delivery is still present (0 losses),
  measured by the last run of this check before unparking.
- **SC-005**: At delivery `git diff --name-status` for the feature shows only added (`A`) files and the CMake include
  line: no `D` or `R` entries (FR-008).

## Assumptions

- Wave lists live under `tests/fixtures/r8_waves/` (MG-1125 clarification; absent at this base) and the count record's disposition list in
  `specs/1099-mg-1099-documentation-consolidation-below-40-docs/disposition-list.tsv`; the check reads both.
- MG-1099 amendment 002 is written in the same batch (S6) as this spec (present at this base as
  `specs/1099-mg-1099-documentation-consolidation-below-40-docs/amendments/002.md`).
- The check is build-independent and runs in the docs suite.
