# Feature Specification: Paper v2 claim table with Holm computed once per family

**Feature Branch**: `feat/mg-795-820-provenance`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-820 (R6-242), theme T17 (Reproducible paper build and provenance), Round 6 paper provenance; kind build;
cost offline. Informs paper reasons C20-R3, C13-R4; moves no claim reason. Part (b) of the Paper v2 evidence pack. Builds
on MG-666 (frozen claim-table rules), MG-679 (results registry) and MG-791 (bundle); uses the one stats package.

## Divergence note

pre-built before MG-769; pass needs the frozen-build run after MG-769, in bulk through MG-786. Specify..implement ran
and the named tests pass on synthetic result sets (planted roots, never of record). The family table and claim table
of record (`docs/lab/engineering/rounds/round6/evidence-release/family-table.json`, `claim-table.md` and `.json`,
written from the committed results of the registered runs on the R6-230 evidence build, by MG-826) stay the only open
task; nothing is written to evidence-release/ before those results exist.

## Why

A claim status must follow from the results by rules fixed before the data (Nosek et al. 2018,
doi:10.1073/pnas.1708274114), and the multiplicity adjustment must be computed once over the final, preregistered
family so that no recorded outcome flips when another entry finishes (Gentleman and Temple Lang 2007,
doi:10.1198/106186007X178663: a reproducible compendium derives every reported number by code from the recorded data).

**Who**: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.

## Definitions

- **Registered entry**: an entry of the experiments file (docs/lab/round6/experiments-r6.md) with its frozen fields:
  evidence weight, claim family, moves, support predicate.
- **Family**: a claim reason (for example C13-R3) that is the claim family of at least one entry. **Preregistered
  members**: every `contrast` entry whose claim family is that reason, whether or not it has run.
- **Raw p**: the primary's p recorded in the entry's committed result file; never recomputed.
- **Counted with p = 1**: a member whose outcome is `not_run`, `not_estimable` or missing (no result file), or whose
  result has no raw p; such a member is named in the family table and the claim table.
- **Holm-adjusted p**: Holm's step-down adjusted p over the family's members, with m = the number of preregistered
  members.
- **Rule holds**: the entry's support predicate evaluated on the Holm-adjusted p: the recorded outcome is `support`
  (the predicate's effect condition held on the raw data) and the adjusted p is below the predicate's `holm_p`
  threshold (0.05 when the predicate states none).
- **Round-level Holm**: Holm over all registered primaries (every contrast entry with a claim family), m = their number.
- **Before status**: the reason's gap type in the inventory as frozen at the round start (column (e) of
  docs/lab/round6/inventory.md: `software-missing`, `experiment-missing`, `both`, `none`, `literature-only`).
- **After status** (by the frozen rules R2 of docs/lab/engineering/rounds/round6/claim-table-rules.md): `measured:
  contrary` (any contrary member of the family), else `newly backed` (a member whose rule holds), else `measured: null`
  (at least one member ran and every member that ran is null), else `measured: not backed after Holm` (a support whose rule fails on the adjusted
  p), else `untested` (no member ran: not_run and not_estimable members named with their reasons, or no member at all).
  Census, check, by_construction and reanalysis entries, contrast entries without a family, and shipped build features
  never change a status.

## Clarifications

### Session 2026-12-06

- Q: Why once? → A: Recomputing a family as entries finish could flip an outcome already recorded; adjusting once over the final primaries keeps every recorded raw result fixed.
- Q: Unrun members? → A: Named in the family table and the claim table and counted with p = 1, so m is the preregistered member count and a missing member can never make the adjustment milder.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Holm once per family (Priority: P1)

The lead computes the family table once from the committed results: per family, every preregistered member with its
raw p, the p used, its adjusted p and whether its rule holds; plus the round-level adjustment.

**Why this priority**: every status depends on the adjusted p.

**Independent Test**: `governance.r6_family_holm_once` on a planted root with a three-member family, a family with a
not_run and a not_estimable member, and entries of other weights.

**Acceptance Scenarios**:

1. **Given** a three-member family with raw p 0.01, 0.04 and 0.03, **When** `evidence.py claims holm` runs, **Then**
   the adjusted p equal an independent reference implementation (0.03, 0.06, 0.06) and m = 3.
2. **Given** a family with three preregistered members of which one ended not_run and one not_estimable, **When** the
   family table is written, **Then** m = 3, both are named and counted with p = 1, and the adjusted p of the run member
   is three times its raw p.
3. **Given** the planted results, **When** the round-level adjustment is computed, **Then** its m is the number of
   contrast entries with a family across all families, and census, check, by_construction and reanalysis entries are
   not members of any family.
4. **Given** the family table is written twice, **When** the files are compared, **Then** they are byte-identical, and
   no result file changed (hashes before and after equal).

---

### User Story 2 - Statuses follow the frozen rules (Priority: P1)

The lead writes the claim table: every inventory reason once, its before status, the entries that target it and its
after status under the frozen rules, plus the round-level count against the frozen threshold.

**Why this priority**: the claim table is what the paper reports; it must never mark a reason backed without a contrast
member whose rule holds.

**Independent Test**: `governance.r6_claim_table_rules` on the planted root and on the repository's own inventory and
rules.

**Acceptance Scenarios**:

1. **Given** a contrast support whose rule holds on the adjusted p and no contrary in its family, **When** `evidence.py
   claims table` runs, **Then** the reason is `newly backed`.
2. **Given** a family with a rule-holding support and a contrary member, **When** the table is written, **Then** the
   reason is `measured: contrary`.
3. **Given** a family whose run members are all null, **When** the table is written, **Then** the reason is `measured:
   null`; **given** a support whose adjusted p fails its threshold, **Then** `measured: not backed after Holm`.
4. **Given** a claim-table-rules file whose hash differs from the frozen one, **When** either command runs, **Then** it
   exits 5 naming the rules file and writes nothing.
5. **Given** the inventory, **When** the table is written, **Then** every reason C01-R1..C20-R4 appears exactly once
   (80 rows for the repository inventory).
6. **Given** the planted results, **When** the table is written, **Then** the round-level count of newly backed reasons
   (rule holding on the round-level adjusted p, no contrary) is printed against the threshold of at least six.

---

### User Story 3 - Instruments and descriptions never back a reason (Priority: P1)

**Independent Test**: `governance.r6_claim_table_no_instrument_backing`.

**Acceptance Scenarios**:

1. **Given** a reanalysis, check, census or by_construction entry with outcome support that lists a reason, **When**
   the table is written, **Then** the reason keeps no backed status (`untested` when nothing else targets it) and the
   entry is listed as a check or description.
2. **Given** a reason that only shipped build features with passing tests address and no entry targets, **When** the
   table is written, **Then** it is `untested`.
3. **Given** a contrast entry without a claim family that lists a reason in its moves, **When** the table is written,
   **Then** the reason's status does not change.

---

### User Story 4 - Every row carries its weight and numbers (Priority: P2)

**Independent Test**: `governance.r6_claim_table_weights`.

**Acceptance Scenarios**:

1. **Given** the planted results, **When** the table is written, **Then** every listed entry shows weight, family,
   moves, raw p, Holm-adjusted p, support rule and outcome; null, contrary, not_estimable and not_run entries appear
   with the same columns as supporting ones.
2. **Given** the Markdown and JSON claim tables, **When** they are compared, **Then** they hold the same reasons,
   statuses and entries, and two writes are byte-identical.
3. **Given** `claims table` without a family table, **When** it runs, **Then** it exits 3.

### Edge Cases

- A result file whose recorded weight or family differs from the entry (MG-679 problem): exit 5, nothing written.
- A family with a single member: Holm equals the raw p.
- A contrary member never needs its rule to hold: any contrary gives `measured: contrary`.
- An entry that targets a reason not in the inventory: listed under `unknown reasons` in the claim table, never dropped.
- A family table written under other rules than the current rules file: `claims table` exits 5 and writes nothing.
- No result file at all (before any registered run): every member counted with p = 1, every reason `untested`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `evidence.py claims holm [--root DIR] [--out DIR]` MUST write family-table.json: per family, m (the
  preregistered member count) and each member's raw p, p used, adjusted p, rule-holds flag, outcome and reason; plus
  the round-level adjustment (m = registered primaries with a family). Result files MUST never be rewritten.
- **FR-002**: Holm MUST be computed once per family over all preregistered members, with not_run, not_estimable and
  missing members counted with p = 1 and named; m MUST never be reduced to the members that ran.
- **FR-003**: `evidence.py claims table [--root DIR] [--out DIR]` MUST write claim-table.md and claim-table.json from
  the family table: every inventory reason once with before status, targeting entries (weight, family, moves, raw p,
  adjusted p, support rule, outcome, role) and after status by the frozen rules (Definitions), and the round-level count
  against the frozen threshold (at least six reasons newly backed).
- **FR-004**: Only a contrast entry whose family is the reason can change its status; census, check, by_construction,
  reanalysis entries, family-less contrast entries and build features MUST never change a status.
- **FR-005**: Both commands MUST refuse (exit 5, nothing written) when the claim-table-rules file's LF sha256 differs
  from the hash frozen by R6-002, when the results registry reports a problem, or (for `claims table`) when the
  family table records another rules hash than the current rules file.
- **FR-006**: Exit codes MUST be the R6-061 classes only: 0 (verdict in `outcome`), 2 usage, 3 io (missing inventory,
  experiments file or family table), 5 validation.
- **FR-007**: Default output folder is docs/lab/engineering/rounds/round6/evidence-release/; nothing is written under
  docs/lab/paper/ and nothing is proposed into the paper; offline, 0 USD; outputs are deterministic (sorted keys, LF).
- **FR-008**: Statistics MUST come from the one stats package (its Holm function); no second Holm implementation in the
  tooling.

### Key Entities

- **Family table** (`midigenesis.r6.family_table.v1`): rules sha256, families (reason, m, members), round level (m,
  members, threshold).
- **Claim table** (`midigenesis.r6.claim_table.v1`): reasons (id, before, after, entries, named p = 1 members), round
  level (count, threshold, met), unknown reasons.

## Success Criteria *(mandatory)*

- **SC-001**: Adjusted p equal the reference implementation to 1e-12 on 100% of planted families.
- **SC-002**: 0 reasons marked newly backed without a contrast member of that family whose rule holds, across all
  planted cases.
- **SC-003**: 80 of 80 repository inventory reasons appear exactly once.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(governance\.r6_family_holm_once|governance\.r6_claim_table_rules|governance\.r6_claim_table_no_instrument_backing|governance\.r6_claim_table_weights)"` passes.

## Assumptions

- The before status is the inventory's gap type (column (e)); the inventory has no other per-reason status field.
- Before the registered runs exist, the commands run only on planted roots and the repository inventory; the release
  (MG-826) writes the files of record.
