# Feature Specification: Doc-dependent critical checks move to typed data, first migration: the IA catalogue (MG-1021)

**Feature Branch**: `round8/mg-1018-1022-resources` (group G5; spec folder bound by `mg_ledger bind MG-1021`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1021 (Round 8 F03-b). Doc-dependent critical checks move to typed data (a structured
mutant fails with a field reason; an editorial rename passes). Acceptance R8F03-AC02. Dependencies MG-1004, MG-1018."

Sources: round8-plan.md (MG-1021 entry), round8-master-plan.md R8F03-AC02, planning note
`F03-governance-retirement.md` on `round8/plan-branch-audit` (design item 3 "Replace", table A.R with 62 doc-dependent
checks; folded in). MG-1004's disposition table (`tests/governance/dispositions.json`, merged from G1) holds the rows.
The fold register has no row naming MG-1021.

Scope decision (lead default, reversible): this feature migrates the one critical check that reads the resource MG-1018
moved, `governance.ia_catalogue` with its self-test `governance.ia_catalogue_negative`, and ships the pattern (assertion
map, structured mutant, editorial rename). The other 61 rows of table A.R are untouched here and stay with MG-1087,
which reviews the disposition table check by check.

## Clarifications

### Session 2026-12-09

Autonomous run (lead rule: no blocking questions); each answer is the recommended option, recorded as a reversible
default.

- Q: Does any ledger feature id count as a valid `moved_by`, or only Round 4 ids? → A: Only Round 4 feature ids, taken
  from typed ledger data: a feature id `MG-n` in the ledger's feature list with `round4.baseline_count < n <=
  round5.baseline_count` (today MG-582..MG-611, the same 30 ids the plan headings gave). The existing planted case
  `feature_round3` (moved_by MG-406, a recorded Round 3 feature) keeps failing.
- Q: How many rules does the check have for the assertion map? → A: 12 (orphan, owner, duplicate, missing, home,
  group, view_only, help, feature, stale_md, input, reachable); SC-004 counts 12.
- Q: Does the docs-view test belong in the dispositions table? → A: No; the table holds governance.* tests only and
  `docs.ia_catalogue_view` is a docs-class test (F44); only the two governance rows change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A wrong catalogue field is reported by name (Priority: P1)

A maintainer edits the information-architecture catalogue (`resources/ux/ia-catalogue.json`) and sets an item's
`moved_by` to a feature that does not exist. The critical check fails and says which item and which field are wrong,
based on the typed feature list (the ledger), not on headings in a planning document.

**Why this priority**: this is the invariant the check protects; it must not depend on prose.

**Independent Test**: the check's planted cases include a catalogue whose item `menu:File` has `moved_by` `MG-999`;
the check fails with that item, the field name `moved_by` and the value.

**Acceptance Scenarios**:

1. **Given** a catalogue item with `moved_by` naming no feature in the ledger, **When** the critical check runs,
   **Then** it fails with `DEFECT feature <item id>: moved_by 'MG-999' is not a Round 4 feature recorded in .autonomy/ledger.json`.
2. **Given** the real catalogue and ledger, **When** the critical check runs, **Then** it passes with 0 orphans and 0
   defects, as before the migration.

---

### User Story 2 - Editing or renaming documents does not break the critical check (Priority: P1)

A writer rewords the Round 4 plan headings, deletes the plan, or renames the generated docs view of the catalogue. The
critical check still passes, because it no longer reads either document.

**Why this priority**: R8F03-AC02 negative: a valid editorial change must not fail a critical check.

**Independent Test**: planted roots where the plan's headings are reworded, where the plan is absent and where the
docs view is renamed; the critical check passes on each.

**Acceptance Scenarios**:

1. **Given** a planted root whose Round 4 plan headings are reworded (no `#### MG-NNN` lines), **When** the critical
   check runs, **Then** it passes.
2. **Given** a planted root with no Round 4 plan file, **When** the critical check runs, **Then** it passes.
3. **Given** a planted root whose docs view file is renamed, **When** the critical check runs, **Then** it passes.

---

### User Story 3 - The docs view is still checked, separately (Priority: P2)

The catalogue's generated docs view stays fresh, but as a docs-view check, not a critical one.

**Independent Test**: the docs-view check fails on a stale planted view and passes on a fresh one; its test is
registered under the docs class.

**Acceptance Scenarios**:

1. **Given** the real catalogue and its docs view, **When** the docs-view check runs, **Then** it passes.
2. **Given** a planted stale view, **When** the docs-view check runs, **Then** it reports `DEFECT stale_md`.

### Edge Cases

- A ledger that cannot be read, is not valid JSON, has no feature list or lacks the round4/round5 baseline counts
  makes the critical check fail with `DEFECT input ledger: ...` (never a pass with an empty feature set).
- `moved_by` absent, null or empty stays allowed (as before).
- The typed UX inventory (`inventory.json`) stays an input of the critical check; moving it out of docs belongs to the
  docs restructure (F43/F44), recorded in the assertion map.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The critical check's `feature` rule MUST take the allowed `moved_by` values from the ledger's Round 4
  feature ids (read only; range from the ledger's round4/round5 baseline counts), and its defect MUST name the item, the field `moved_by`, the value and the ledger.
- **FR-002**: The critical check MUST NOT read the Round 4 plan or the catalogue's docs view.
- **FR-003**: The docs-view freshness rule (`stale_md`) MUST run only with a docs-view option, registered as a separate
  test in the docs class (`docs.ia_catalogue_view`), and its `--write-md` behaviour stays.
- **FR-004**: The self-test MUST include: the structured mutant (field reason), the three editorial cases (reworded
  plan, absent plan, renamed view) passing, an unreadable-ledger case failing, and the stale view failing under the
  docs-view option; all existing planted cases keep their verdicts.
- **FR-005**: An old/new assertion map MUST list every rule of the check with its input before and after.
- **FR-006**: The disposition rows of `governance.ia_catalogue` and `governance.ia_catalogue_negative` MUST be updated
  in the same change (invariant wording, reason naming MG-1021); the disposition check stays green.

### Key Entities

- **Assertion map**: per rule: name, input before, input after, class (critical / docs view).
- **Round 4 feature ids**: ids `MG-n` of the ledger's feature list with round4.baseline_count < n <=
  round5.baseline_count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 structured mutant fails with the field reason.
- **SC-002**: 3 of 3 editorial changes pass the critical check.
- **SC-003**: the critical check on the real repository passes with the same item count and inventory-coverage count as
  before the change, 0 orphans and 0 defects.
- **SC-004**: every rule (12) appears in the assertion map; 0 critical rules read prose after the change (the docs-view
  rule reads only the generated view).

## Assumptions

- Depends on MG-1004 (dispositions table) and MG-1018 (catalogue at resources/ux).
- The ledger is the typed record of features (read only; never written here).
- Builds and tests only through the token wrappers.
