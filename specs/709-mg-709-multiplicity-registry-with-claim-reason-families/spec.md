# Feature Specification: Multiplicity registry with claim-reason families declared before any run

**Feature Branch**: `feat/mg-708-722-stats-validity`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-709 (R6-123) Multiplicity registry with claim-reason families declared before any run:
one registry of every hypothesis test of every Round 6 entry from the frozen experiments file (fields methods,
fallback, family, moves, support_rule); one confirmatory family per claim reason; raw p only in entry results; Holm
across each whole family once in R6-090 (members that did not run count as p = 1 and are listed); exploratory
secondaries per entry with Benjamini-Hochberg at q 0.05; the registry frozen with its sha256 beside the entry hashes and
checked by the runner; any p without a registry key refused. Acceptance: ctest governance.r6_multiplicity_registry,
governance.r6_multiplicity_unregistered_refused, governance.r6_multiplicity_claim_families."

## Clarifications

### Session 2026-12-06

- Q: Which keys count as a p-value in a result? → A: A key named `p`, starting with `p_` or ending in `_p` (and
  `p_value`), whose value is a number; a null value is not a p-value. `support_predicate_raw` and similar non-p keys
  are not affected.
- Q: Is the registry rewritten when a new entry is frozen? → A: Yes, by the same freeze write: new entries add rows
  and their families; a row of a recorded entry that changes is refused unless a deviation entry names the new hash.
- Q: At what level are families adjusted? → A: alpha 0.05 for Holm (claim-table rules), q 0.05 for BH; both
  recorded in the registry so R6-090 never chooses them.
- Q: Does the runner need the statistics package for these checks? → A: No. The registry and the result checks live
  with the freeze reader (no statistics), so the runner still never imports the statistics package.
- Q: Any provider, network or spend? → A: None; offline, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every test declared before any run (Priority: P1)

The lead freezing experiment entries needs one registry, derived from the frozen entries, that says which p-value of
which entry belongs to which family, so no test can be added, dropped or moved after results are seen.

**Why this priority**: claim reasons are backed only through Holm-adjusted primaries (claim-table rules); a family
assembled after the fact would make the adjustment meaningless.

**Independent Test**: `governance.r6_multiplicity_registry`.

**Acceptance Scenarios**:

1. **Given** the frozen experiments file, **When** the freeze tool writes, **Then** the registry file lists one
   confirmatory family per claim reason named by a contrast entry's family field, each family holding the primary key
   (`Exx.primary`) of every entry naming that reason, and one exploratory family per contrast entry (`Exx:exploratory`,
   member keys `Exx.secondary.<id>`); its sha256 is recorded in the frozen record beside the entry hashes.
2. **Given** the committed registry, **When** it is regenerated, **Then** it is byte-identical and its sha256 equals
   the recorded one; **given** a planted edit that moves a primary to another family, **Then** the freeze check
   refuses it (exit 7) until a deviation entry names the old and new hash.
3. **Given** a new entry being frozen, **Then** freezing is refused when a contrast entry has no family, the family is
   not a claim-reason id (`Cxx-Rn`), the family is not one of the entry's moves, a census, check, by_construction or
   reanalysis entry names a family, or the support predicate names more than one p-value.

---

### User Story 2 - Unregistered and adjusted p-values refused in results (Priority: P1)

The experiment runner must refuse an entry result that carries a p-value the registry does not know, a primary with more
than one p-value, or any adjusted p or outcome derived from one (only R6-090 writes those).

**Why this priority**: a stray p-value is an unplanned test; an entry-level adjustment would split a family.

**Independent Test**: `governance.r6_multiplicity_unregistered_refused`.

**Acceptance Scenarios**:

1. **Given** a result with `primary.p_raw` for a registered contrast entry and `secondaries[i].p_raw` with an id,
   **Then** it is accepted.
2. **Given** a p-value at any other key (for example `extra.p` or `primary.p_two_sided` beside `p_raw`), a census
   result with a p-value, or a secondary p without an id, **Then** the runner refuses the result (exit 5, not_run)
   naming the key.
3. **Given** a key containing `holm`, `adjust`, `fdr` or `q_value` anywhere in the result, **Then** it is refused.

---

### User Story 3 - Families adjusted once, across every member (Priority: P1)

R6-090 computes adjusted p-values once per family over the final primaries; a reason named by two entries is adjusted
across both, and a member that did not run counts as p = 1 and is listed.

**Independent Test**: `governance.r6_multiplicity_claim_families`.

**Acceptance Scenarios**:

1. **Given** a planted registry whose reason C90-R1 is named by two entries with raw p 0.01 and 0.04, **When**
   families are adjusted, **Then** Holm runs with m = 2 across both (adjusted 0.02 and 0.04), not per entry.
2. **Given** a member without a result, **Then** it enters Holm as p = 1 and is listed as not run.
3. **Given** exploratory secondaries, **Then** they are adjusted by Benjamini-Hochberg at q 0.05 within their entry,
   labelled exploratory and never used to back a reason.
4. **Given** a constructed four-test example p = 0.01, 0.04, 0.03, 0.005 (checked against the step-down definition of
   Holm 1979, not a published table: adjusted 0.03, 0.06, 0.06, 0.02, so 0.005 and 0.01 are rejected at 0.05) and the
   published Benjamini-Hochberg 1995 fifteen-test example, **Then** Holm gives those adjusted values, BH rejects the
   documented four, and both agree with an independent brute-force definition in the test.

### Edge Cases

- A contrast entry whose family is `none`: refused at freeze (inferential entry without a family).
- Two entries naming the same reason: one family, two members; never two families.
- A null p (`p_raw: null`) is not a p-value: censuses may carry it.
- An exploratory family with no reported secondaries is empty and adjusts nothing.
- Recorded entries are not re-judged (add-only freeze, as MG-705): the new refusals apply to entries frozen from now on;
  every recorded entry already satisfies the family rules.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The freeze tool MUST build the multiplicity registry from the frozen entries' machine-readable fields
  (weight, family, moves, methods, fallback, support predicate) and write it as one generated file
  (`scripts/experiments/multiplicity_registry.json`), never hand-edited.
- **FR-002**: Confirmatory families MUST be keyed by claim-reason id (`Cxx-Rn`) and hold the primary key of every
  contrast entry naming that reason; each primary appears in exactly one family.
- **FR-003**: Each contrast entry MUST get one exploratory family (`Exx:exploratory`, BH at q 0.05) whose members are its
  secondaries (`Exx.secondary.<id>`); exploratory families never back a reason.
- **FR-004**: Census, check, by_construction and reanalysis entries MUST have no family and no registry key.
- **FR-005**: The freeze record MUST store the registry's sha256 (and its path) beside the entry hashes; the freeze
  check MUST regenerate the registry and refuse a mismatch unless the last deviation entry
  (`{date, reason, old, new}`, added by hand by the lead in the amendment window, never by a tool) names the current
  hash; registry rows of recorded entries never change silently.
- **FR-006**: Freezing a new entry MUST be refused (exit 7) for: a contrast entry without family; a family that is not
  `Cxx-Rn` (pattern `C` two digits `-R` digits, e.g. C02-R1); a family not among the entry's moves; a non-contrast
  entry with a family; a support predicate naming more than one p-value (more than one token `p`, `p_raw`, `holm_p` or
  another word ending in `_p` in the predicate text).
- **FR-007**: The runner MUST refuse (not_run, exit 5) a result with a p-valued key outside `primary.p_raw` and
  `secondaries[i].p_raw`, a primary with more than one p-valued key, a p-value in an entry with no registry key, and
  any key naming an adjustment (`holm`, `adjust`, `fdr`, `q_value`) anywhere in the result.
- **FR-008**: The statistics package MUST have exactly one Benjamini-Hochberg function and one family adjustment
  function that applies the package's Holm (confirmatory) and BH (exploratory) to a registry and a table of raw p-values,
  with not-run members at p = 1 and listed; nothing else under scripts/experiments/ defines Holm or BH (the test counts
  `def holm` and `def bh` definitions across scripts/experiments/: exactly one each, in stats.py).
- **FR-009**: The runner and the freeze tool MUST NOT call Holm or BH (raw p only; adjustment runs once in R6-090).

### Key Entities

- **Registry**: schema `midigenesis.r6.multiplicity_registry.v1`; families {id: {kind, correction, level, members or
  member_prefix}}; entries {Exx: {weight, family, moves, methods, fallback, support_rule, keys}}.
- **Registry freeze record**: frozen.json `multiplicity_registry` {path, sha256, deviations}.
- **Adjusted family table** (R6-090 output): per family the members with raw p, run flag, adjusted p, rejected.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of contrast entries' primaries appear in exactly one confirmatory family equal to their family field,
  which is one of their moves; 0 non-contrast entries appear.
- **SC-002**: BH reproduces the published 1995 worked example, Holm reproduces the constructed four-test values, and
  both match the brute-force definitions (0 differences).
- **SC-003**: 4 of 4 planted bad results (unregistered p, two primary p, census p, adjusted key) and 1 of 1 planted
  registry edit are refused; 5 of 5 planted bad entries are refused at freeze.
- **SC-004**: A two-entry reason family is adjusted with m = 2 (adjusted values 0.02 and 0.04 for raw 0.01 and 0.04).
- **SC-005**: The three named governance tests pass and write their evidence to
  `.autonomy/evidence/MG-709/multiplicity-selftest.json`.

## Assumptions

- Secondary ids are chosen by the entry's analysis (`secondaries[i].id`); the registry fixes the prefix, not a list,
  because the frozen entries name secondaries in prose only (the exploratory family is never used to back a reason).
- R6-090 (the evidence pack) calls the family adjustment function; this feature ships and tests it.
- The deviation path is the same record shape as the MG-717 level-set freeze.
