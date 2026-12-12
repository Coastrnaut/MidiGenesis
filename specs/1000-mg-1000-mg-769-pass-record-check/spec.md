# Feature Specification: MG-769 pass record check and owner authority matrix

**Feature Branch**: `round8/mg-1000-1004-governance` (group G1; spec folder `specs/1000-mg-1000-mg-769-pass-record-check`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1000 (Round 8, handle R8F01 part a, group G1, wave 1). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` §1.1 (OD-R8-4, OD-R8-16,
A-H), §2.1, §6 R8F01 and acceptance R8F01-AC03 and R8F01-AC04. Planning note: `F01-authority-integration-hygiene.md`
on `round8/plan-g1-census` (folded in here; not copied to permanent docs).

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible lead default (no blocking questions).

- Q: Does "committed freeze evidence" mean the files exist in the checked revision, or must the check read the gated
  commit's tree through Git? → A: The checked revision's tracked file list (the CTest driver's `git ls-files` list;
  without a list, presence on disk). The check starts no process. Reading a cited commit's tree is the reachable spec
  history API of MG-1003 and is not duplicated here.
- Q: Where is MG-769's successor named, given the ledger has no successor field? → A: In the authority matrix field
  `mg769_successor` (empty now). No ledger schema change in this feature; F01-b/F02 may add a ledger field later and
  this check then reads both.
- Q: Which phase does the authority check use when `--phase` is not given? → A: Both phases are evaluated and printed;
  the matrix also records `x06_closed` (false now), and the check refuses `x06_closed: true` without an `x06_record`
  source, so nobody can flip the phase by editing one boolean.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Only a fully evidenced original MG-769 pass is accepted (Priority: P1)

The PM and the lead need proof that MG-769 (evidence-build freeze) is recorded `pass` only on its original contract:
tasks T015 to T023 of its own tasks list all ticked and the committed freeze evidence (the evidence-build record and
the freeze-env record) present in the repository. A pass without one of those is a fake pass and must be refused.
A later successor feature must have its own id; it can never reuse MG-769's id or turn MG-769's state.

**Why this priority**: OD-R8-4 says MG-769 passes only on its original T015-T023 including committed freeze-env,
with actual evidence, and is superseded thereafter, never manufactured. Every Round 8 start rule (OD-R8-16) hangs on
that record.

**Independent Test**: run the `freeze-pass` check on the repository (accepted) and its planted self-test (one task
unticked, freeze-env missing, pass without a gated revision, successor reusing the id, successor equal to an
unknown id): each planted defect is refused with a reason naming MG-769 and the missing item.

**Acceptance Scenarios**:

1. **Given** the ledger records MG-769 `pass` with a gated revision, its tasks list has T015-T023 all ticked and both
   evidence records are tracked, **When** the check runs, **Then** it prints `freeze pass: OK` with the nine task ids
   and both evidence paths and exits 0.
2. **Given** a fixture where one of T015-T023 is unticked, **When** the check runs, **Then** it exits 1 with
   `FAIL: MG-769: pass recorded but task T0NN is not ticked`.
3. **Given** a fixture where freeze-env.json is absent or untracked, **When** the check runs, **Then** it exits 1 naming
   the missing evidence path.
4. **Given** a fixture where MG-769 is `pending` and the items are incomplete, **When** the check runs, **Then** it
   exits 0 and reports `MG-769 pending (not eligible: <missing items>)`; an incomplete original stays pending and
   nothing is invented.
5. **Given** a fixture whose authority data names a successor equal to MG-769, or a successor id that is not in the
   ledger, **When** the check runs, **Then** it exits 1 naming the successor problem.

---

### User Story 2 - Owner authority is evaluated by scope before and after X06 (Priority: P2)

The PM needs one typed decision matrix of the owner rules that govern Round 8 (CLAUDE.md lines, constitution
principle, steer.md section 10, OD-R8-1..16, A-H) with source, date, scope and effect, and a check that says which
rules apply before X06 and which apply after it. Live RC1 stays governed by its rules until the actual X06 closeout;
new Round 8 policy applies only after it (isolated Round 8 work on round8/* branches is the one OD-R8-16 exception).
Unknown historical D08 codes and unapproved I-R proposals are listed as not mapped, never given an invented effect.

**Why this priority**: R8F01-AC04; conflicts between the freeze policy and the Round 8 plan must be resolved by data,
not memory, and the PM signs the matrix off independently.

**Independent Test**: run the `authority-matrix` check with `--phase before-x06` and `--phase after-x06` on the
committed matrix and on planted fixtures (a not-mapped row with an effect, an unknown scope, a missing source, an
after-X06 rule reported as live before X06).

**Acceptance Scenarios**:

1. **Given** the committed matrix, **When** the check runs with `--phase before-x06`, **Then** every `rc1` rule and
   every `isolated-round8` rule is listed as applying and every `after-x06` rule as not yet applying, and the check
   exits 0.
2. **Given** the same matrix, **When** the check runs with `--phase after-x06`, **Then** `rc1` rules are listed as
   closed, `after-x06` and `isolated-round8` rules as applying.
3. **Given** a fixture row with status `not-mapped` that carries an effect or a scope, **When** the check runs,
   **Then** it exits 1: a not-mapped row is never invented.
4. **Given** a fixture row with a missing source, an invalid date or a scope outside the four allowed values, **When**
   the check runs, **Then** it exits 1 naming the row id and the field.
5. **Given** the matrix's PM sign-off field is empty, **When** the check runs, **Then** it reports
   `PM sign-off: pending` and still exits 0 (the sign-off is a reviewer act, not a check result).

### Edge Cases

- The tasks list uses `[x]` or `[X]`: both count as ticked; any other mark is unticked.
- A task line for one of T015-T023 is missing entirely: refused as a missing task, not as unticked.
- MG-769 is missing from the ledger: exit 2 (input error), never 0.
- MG-769 is `blocked`: reported like pending (not eligible), exit 0.
- `.autonomy/evidence/` paths in the MG-769 record are local only (gitignored): their absence is not a defect
  (existing repository rule); the committed records under docs/lab/engineering/rounds/round6/ are required.
- Duplicate rule ids in the matrix: refused.
- The matrix file is missing or is not valid JSON: both checks exit 2 (input error) with the path; `freeze-pass`
  never treats a missing matrix as "no successor".
- `--phase` missing: both phases are evaluated and printed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The `freeze-pass` check MUST read the ledger record of MG-769 and, when its state is `pass`, require:
  T015, T016, T017, T018, T019, T020, T021, T022 and T023 present and ticked in `<spec_path>/tasks.md`; a 40-hex
  `source_revision`; a non-empty `evidence` list; and the committed evidence records
  `docs/lab/engineering/rounds/round6/evidence-build.json` and `docs/lab/engineering/rounds/round6/freeze-env.json`
  present and tracked (in the git file list when the CTest driver passes one).
- **FR-002**: A `pass` that misses any item of FR-001 MUST be reported as a defect naming MG-769 and the item (exit 1).
- **FR-003**: When MG-769 is `pending` or `blocked`, the check MUST report eligibility (`eligible` or `not eligible`
  with the missing items) and exit 0; it MUST never change or suggest a state.
- **FR-004**: The check MUST verify the successor named in the authority matrix (`mg769_successor`, empty until one is
  allocated): it MUST differ from MG-769, exist in the ledger, and MG-769's record MUST stay its own entry (exactly one
  ledger record with id MG-769).
- **FR-005**: The owner authority matrix MUST be typed data at `tests/governance/r8/authority.json` with, per rule:
  id, source (commit or file reference), date (YYYY-MM-DD), scope (`rc1`, `isolated-round8`, `after-x06`, `all`),
  status (`approved` or `not-mapped`) and effect text.
- **FR-006**: The `authority-matrix` check MUST evaluate the matrix for `--phase before-x06` and `--phase after-x06`
  and print, per rule, `applies`, `not yet` or `closed` as defined in User Story 2.
- **FR-007**: A `not-mapped` row (unknown D08 codes, unapproved I-R proposals) MUST have an empty effect and scope
  `none`, and is never listed as applying; any other content is a defect.
- **FR-008**: Rows with a missing or malformed field, an unknown scope or status, or a duplicate id MUST be refused
  with the row id and the field (exit 1).
- **FR-009**: The matrix MUST carry a `pm_signoff` field; empty means pending and is reported, not failed. It MUST
  carry `x06_closed` (boolean) and `x06_record`; `x06_closed: true` with an empty `x06_record` is a defect.
- **FR-010**: Both checks MUST have planted self-tests covering every refusal of FR-002, FR-004, FR-007 and FR-008 and
  every acceptance scenario, registered as CTest tests `governance.r8_freeze_pass`, `governance.r8_freeze_pass_selftest`,
  `governance.r8_authority_matrix` and `governance.r8_authority_matrix_selftest`.
- **FR-011**: Both checks MUST be read-only, start no process, use no network, and never read `out/` or the holdout.
  No provider path exists here, so the consent, no-resend, no-silent-switch and privacy rules are not engaged; the
  checks print no secrets (they read no credential file).
- **FR-012**: Exit codes for both checks: 0 accepted (including pending or blocked MG-769 and a pending PM sign-off),
  1 defects found, 2 input error (ledger, tasks list or matrix unreadable, MG-769 absent).
- **FR-013**: Evidence of a run is the CTest log of the four tests: each passes only on its final OK line
  (`freeze pass: OK`, `authority matrix: OK`, `<check> self-test: OK`), and the ledger record of this feature names
  the gate manifest that holds those logs.

### Key Entities

- **MG-769 pass record**: the ledger entry (state, source_revision, evidence, spec_path) plus its tasks list and the
  two committed evidence records.
- **Authority rule**: one row of the matrix (id, source, date, scope, status, effect).
- **Successor**: a later feature id that supersedes MG-769's role; its own record, never MG-769's.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the branch revision the `freeze-pass` check accepts the recorded MG-769 pass (9 of 9 tasks ticked, 2
  of 2 committed evidence records present).
- **SC-002**: 100% of the planted defects (unticked task, missing task line, missing freeze-env, missing revision,
  successor reuse, unknown successor) are refused with MG-769 or the successor named in the message.
- **SC-003**: The committed matrix lists every OD-R8-1..16 decision and A-H, the CLAUDE.md freeze transition rule,
  steer.md section 10 and the constitution, and every unresolved D08 code and I-R proposal as not mapped; the check
  reports the applying set for both phases.
- **SC-004**: 100% of the planted matrix defects are refused with the row id and field.

## Assumptions

- The four-digit id chore is merged into round8/integ (ledger ids MG-1000+ parse); this branch is cut from it.
- MG-769 is recorded `pass` on this branch's base (gate 20261209T213937Z on 06b90be17); the record correction
  (amendment 002 on main, 077cfc9ee) is not on this branch and changes no fact this check reads.
- X06 has not happened; the matrix records `x06_closed: false`. The check takes the phase as an argument so both sides
  are testable now.
- The PM sign-off (independent reviewer) is recorded later in `pm_signoff`; this feature drafts the matrix.
- The constitution amendment text (2.4.0) is out of scope here: it needs the owner's direct words in the lead session.
- Runbook items R8F04-AC02/04/06 are operator conduct (master plan §2.3), not part of this feature.
