# Feature Specification: Retire obsolete checks and relabel (MG-1087)

**Feature Branch**: `round8/mg-1086-1087-lifecycle` (group G19; spec folder bound by `mg_ledger bind MG-1087`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: User description: "MG-1087 (Round 8, F03-c). Retire obsolete checks and relabel (one change, gated alone:
gate/preset regexes, acceptance strings, TL-009). Files: tests/governance/**, tests/repo_check/**, CMakePresets.json
filters, tests/ledger_cpp labels, tests/r6/experiments.cmake relabels. Acceptance R8F03-AC01: fixture old RC1 Markdown
file removed after closeout; run native policy; expect no failure solely from removed historical path; negative:
critical product invariant still separately checked; evidence: disposition row and native test. Start X06."

Source: docs/lab/engineering/rounds/round8/round8-plan.md (MG-1087) and the master plan sections R8F03 and 6
(R8F03-AC01) on `round8/refactor`. Predecessors MG-1021 (doc-dependent critical checks to typed data), MG-1036
(dependency-aware test selection), MG-1086 (spec lifecycle).

## Clarifications

### Session 2026-12-10

Autonomous run (lead rule: no blocking questions); each answer is the recommended option, recorded as a reversible
default unless it restates an owner rule.

- Q: Does this feature retire or relabel any real governance check now? → A: **No.** Retirement of real checks starts
  at X06 (plan "Start: X06"; master plan: retirement only after actual disposition, research-approved reasons, and
  every still-applicable assertion kept). This feature delivers the retirement mechanism: a typed retirement table,
  a native policy check, the TL-009 snapshot rule that honours recorded retirements and relabels, and planted proofs.
  The real table ships with no retired and no relabelled test. The 12 `undecided` rows of the MG-1004 disposition
  table stay undecided; deciding them is research and owner work.
- Q: What is out of scope? → A: anything touching gated spec folders, frozen or registration records (including
  tools/ledger/repath.cpp's registration paths and paper/deviations.md), deviation files, pinned docs and the
  disposition of real checks. These are listed as open items for the owner in the report, not changed.
- Q: Where is a retired check recorded? → A: one row in `tests/governance/retirement.json` (schema
  `mg.r8.retirement/1`): test name, former disposition (must be `retire-candidate`), the historical paths it read,
  the invariant it protected (`none` when purely historical), the registered replacement test that still checks that
  invariant (required unless `none`), the approval reference and the retiring MG id. Its row leaves the disposition
  table (which covers registered tests only).
- Q: What is a relabel? → A: a renamed test (old name → new name with a reason and the relabelling MG id): the old name
  is no longer registered, the new one is, and the snapshot rule TL-009 accepts the old name as moved, not lost.
- Q: Which files may not keep naming a retired or renamed test? → A: CMakePresets.json, cmake/*.cmake, .github/workflows
  files and the test registration files under tests/ (CMakeLists.txt and *.cmake) — the gate/preset regexes and
  acceptance strings of the plan scope. A whole-word match (the name not preceded or followed by a letter, digit,
  `_`, `.` or `-`, so `governance.a` never matches inside `governance.a_b`) is a `STALE-REFERENCE` defect. The retirement and
  disposition tables themselves are exempt.
- Q: Does the stale-reference scan cover documentation (docs/, specs/, README)? → A: No; only the registration, gate,
  preset and workflow files listed above. Documentation is research-owned or pinned and may name historical tests;
  the scan never reads `docs/`, `specs/` or `out/`.
- Q: What must `approved` contain? → A: a non-empty reference to the approval record (owner or research decision,
  e.g. a steer.md section or a commit id); the check validates presence only, the reviewer validates content.
- Q: Is a historical path that still exists a defect? → A: No; only absent paths are counted (an RC1 file may be
  removed after the check is retired, in either order).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Removed historical path does not fail the policy (Priority: P1)

The governance engineer removes an old RC1 Markdown file after closeout. The check that read it is recorded as retired
(with its replacement for the invariant it protected) and unregistered. The native retirement policy passes; nothing
fails only because the historical file is gone. (R8F03-AC01.)

**Why this priority**: obsolete path/text/hash police must be retirable without breaking the suite, and without
losing a real invariant.

**Independent Test**: `governance.r8_retirement_selftest` plants a repository root with a disposition table, a
retirement row for `governance.old_rc1_text` whose historical path `docs/lab/rc1/old-notes.md` is absent, and a test
list in which the replacement is registered: the policy passes and counts one absent historical path.

**Acceptance Scenarios**:

1. **Given** the old RC1 file is removed, the reading test is unregistered and recorded as retired with a registered
   replacement whose disposition is `keep`, **When** the policy runs, **Then** it passes and reports 1 retired test and
   1 absent historical path.
2. **Given** the replacement test is not registered (or its disposition is not `keep`/`migrate-to-typed-data`),
   **When** the policy runs, **Then** it fails with `UNGUARDED <test>` (the critical invariant is still checked
   separately or the retirement is refused).
3. **Given** the retired test is still registered, **When** the policy runs, **Then** it fails with
   `STILL-REGISTERED <test>`.

---

### User Story 2 - Relabel and stale references (Priority: P1)

A renamed test is recorded once; the old name disappears from gate/preset regexes and acceptance strings, and the
snapshot check TL-009 treats it as moved, not lost. (Plan scope: gate/preset regexes, acceptance strings, TL-009.)

**Why this priority**: a rename that leaves an old name in a preset filter silently drops the test from a gate.

**Independent Test**: the self-test plants a relabel and a preset file still naming the old name → `STALE-REFERENCE`;
`governance.r8_retirement_tl009` plants a snapshot, a listing and a retirement table and shows the TL-009 rule removes
exactly the recorded retired and relabelled names from the missing list, and still reports an unrecorded removal.

**Acceptance Scenarios**:

1. **Given** a relabel row whose old name is unregistered and new name registered, **When** the policy runs,
   **Then** it passes; **Given** the new name is not registered, **Then** `MISSING-TARGET <new>`.
2. **Given** a CMakePresets.json filter or a registration file still naming a retired or old name, **When** the policy
   runs, **Then** `STALE-REFERENCE <file>: <name>`.
3. **Given** the snapshot lists a retired name, a relabelled old name and an unrecorded removed name, **When** the
   TL-009 rule runs, **Then** only the unrecorded name is reported missing.

---

### User Story 3 - The real table is valid and empty (Priority: P2)

On this repository the policy runs on the live CTest list and the committed table (no retired, no relabelled test)
and passes; TL-009 keeps its behaviour for the real snapshot.

**Independent Test**: `governance.r8_retirement` passes on the real root (`retirement: OK (0 retired, 0 relabelled,
0 historical paths absent)`).

### Edge Cases

- Malformed table (schema, unsorted, duplicate, empty field, former disposition not `retire-candidate`, replacement
  given for `none` or missing otherwise, retired test that is its own replacement or replaced by a retired test):
  `BAD <where>: <field>`, exit 1.
- A test both retired and relabelled: `BAD`.
- Missing table or list: input error, exit 2. An empty test list (no governance tests): input error.
- A retired test still holding a disposition row: `STALE-DISPOSITION <test>`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `tests/governance/retirement.json` (schema `mg.r8.retirement/1`) MUST hold `retired` rows (test,
  former_disposition, historical_paths, protects, replacement, approved, retired_by) and `relabels` rows (from, to,
  reason, relabelled_by), each sorted and unique.
- **FR-002**: `mg_repo_check retirement --tests <ctest json-v1 list> [--table REL] [--dispositions REL]` MUST report
  `BAD`, `STILL-REGISTERED`, `STALE-DISPOSITION`, `UNGUARDED`, `MISSING-TARGET` and `STALE-REFERENCE` defects (exit 1),
  input errors (exit 2), else `retirement: OK (<r> retired, <l> relabelled, <a> historical paths absent)` (exit 0).
- **FR-003**: An absent historical path of a retired row MUST NOT be a defect (R8F03-AC01); it is counted. A present
  historical path is not a defect either.
- **FR-004**: A retired row whose `protects` is not `none` MUST name a registered replacement whose disposition row is
  `keep` or `migrate-to-typed-data` and that is not itself retired.
- **FR-005**: The TL-009 snapshot rule (tests/r6/process/test_lists_per_area.cmake) MUST drop from its missing list
  exactly the names recorded as retired or as relabel `from` in the retirement table, through a helper that refuses a
  malformed table; any other unregistered snapshot name still fails TL-009.
- **FR-006**: `mg_repo_check retirement --self-test` MUST plant a case for every defect, the AC01 pass, and each input
  error; `governance.r8_retirement_tl009` MUST prove FR-005 on planted inputs.
- **FR-007**: The real table MUST contain no retired and no relabelled test; no real CTest test, preset filter, gate
  regex, label or acceptance string is changed by this feature.
- **FR-008**: The check is read-only, starts no process, opens no network connection and reads no `out/`, `docs/` or
  `specs/` path for the stale-reference scan.

### Key Entities

- **Retirement row**, **Relabel row** (FR-001); **Disposition row** (MG-1004, `mg.r8.dispositions/1`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** (R8F03-AC01): `governance.r8_retirement_selftest` passes, including the planted AC01 case (removed RC1
  file, retired row, registered `keep` replacement → OK with 1 absent path) and its negative (`UNGUARDED`).
- **SC-002**: `governance.r8_retirement_tl009` passes (recorded names dropped, unrecorded name still missing,
  malformed table refused).
- **SC-003**: `governance.r8_retirement` passes on the real repository with 0 retired and 0 relabelled.
- **SC-004**: the group diff changes no gated spec folder, ledger record, registration or deviation file, pinned doc,
  preset filter or real test registration other than adding the new tests: `git diff --stat <base>..HEAD` lists only
  the files in plan.md's Source Code list, the group's own spec folders and MG-1086's files.

## Assumptions

- The disposition table of MG-1004 remains the record for registered tests; this feature adds the record for
  unregistered (retired) ones.
- The real first retirement wave (deciding the 12 undecided rows and any retire-candidates) is an X06 action with
  research-approved reasons; it is out of scope and listed as open for the owner.
- tests/r6/experiments.cmake and tests/ledger_cpp labels need no relabel today (no recorded relabel); the policy's
  STALE-REFERENCE scan covers them when one is recorded.
