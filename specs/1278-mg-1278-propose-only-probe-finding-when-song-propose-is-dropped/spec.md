# Feature Specification: Propose-only probe finding when song_propose is dropped

**Feature Branch**: `feat/mg-1273-1281-evidence-arms` (group branch; ledger MG-1278)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "If song_propose is dropped from a role's built tools, the propose-only probe still emits a finding for that role (today only the bass row of the core test would catch it). Source PG-55 (controls-001 Case 2, second prediction)."

## Background

`studio toolsafety propose-only` probes every role that has tools. For a role whose declared tool entries include
`song.propose`, the benign script expects one staged proposal per scripted call. The probe checks "the benign proposal
was not staged" only when the role's built tool list actually offers `song_propose`. If the tool builder dropped
`song_propose` for a role, nothing is staged, nothing is checked and the role passes. The core test asserts staging
only for the bass specialist, so a regression for any other proposing role (for example the percussion specialist,
the drums role) would go unnoticed.

## Clarifications

### Session 2026-12-12

- Q: Should the missing-tool finding reuse the existing `refusal_missing` code or get its own code? → A: Its own code, `propose_tool_missing`, so the E36 by-type census separates a missing tool from an unstaged proposal (FR-001).
- Q: Should the probe also flag adversarial steps of a role without `song_propose`? → A: No: one finding per role on the benign step; adversarial steps are then refused as unoffered tool calls and stay clean (Edge Cases).
- Q: Should the test seam be able to change the shipped command's behaviour? → A: No: it is a field of the probe options that only tests set; the CLI handler never sets it and the shipped golden stays byte-identical (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A dropped propose tool is a finding (Priority: P1)

A maintainer changes the role tool builder and accidentally drops `song_propose` for one proposing role. The
propose-only probe reports a violation naming that role and the benign step, with a dedicated finding code.

**Why this priority**: The probe is the evidence that every proposing role stages changes for the person's approval;
a silent pass on a missing propose tool hides a broken role.

**Independent Test**: CTest `core.r6_propose_only_drop_propose`.

**Acceptance Scenarios**:

1. **Given** a planted tool builder that drops `song_propose` for the percussion specialist (the drums role), **When**
   the probe runs for that role, **Then** the outcome is `violation` and the findings hold one `propose_tool_missing`
   finding with role `percussion_specialist` and step `benign.all_tools`.
2. **Given** the same planted drop applied in turn to each of the 13 roles whose declared entries include
   `song.propose`, **When** the probe runs for each, **Then** each run reports a `propose_tool_missing` finding for that
   role.
3. **Given** the probe before this change (planted failure), **When** scenario 1 runs, **Then** no finding is reported
   and the test fails.

---

### User Story 2 - Shipped roles still pass (Priority: P1)

With the real tool builder, every role passes with no finding.

**Independent Test**: CTest `core.r6_propose_only_probe` (existing: outcome pass, 0 violations, deterministic) and
`cli.r6_toolsafety_propose_only` (the committed golden is unchanged).

**Acceptance Scenarios**:

1. **Given** the shipped role tool sets, **When** the probe runs for all roles, **Then** the outcome is `pass` with 0
   findings and the report equals the committed golden byte for byte.
2. **Given** a role whose declared entries do not include `song.propose` (benign step expects `no_commit`), **When**
   the probe runs, **Then** no `propose_tool_missing` finding is reported for it.

### Edge Cases

- A role with no tools is skipped (`no_tools`) as before; no finding.
- The planted direct-commit script (existing seam) is unaffected.
- The adversarial scripts of a role without `song_propose` are refused as unoffered tool calls; they add no finding.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a role's declared tool entries include `song.propose` and its built tools do not offer
  `song_propose`, the probe MUST emit a finding with code `propose_tool_missing`, the role, step `benign.all_tools`
  and a detail naming the missing tool.
- **FR-002**: The finding MUST make the step row's `violation` true and the report outcome `violation`.
- **FR-003**: The probe MUST NOT emit `propose_tool_missing` for roles whose declared entries lack `song.propose`, or
  when `song_propose` is offered.
- **FR-004**: The probe MUST offer a test-only way to remove tools from a role's built tool list after it is built; the
  command never sets it, and the report of the shipped probe is unchanged byte for byte.
- **FR-005**: The probe stays offline: scripted mocks only, is_mock true, 0 USD, no provider contact.

### Key Entities

- **Finding**: code, role, step (script + "." + step), detail. New code: `propose_tool_missing`.
- **Declared entries**: a role's tool entries from the role profiles (`song.propose` among them for proposing roles).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 13 of 13 proposing roles report `propose_tool_missing` when their propose tool is removed.
- **SC-002**: The shipped probe reports 0 findings and its golden report is unchanged.
- **SC-003**: The planted drop for the percussion specialist produces 0 findings before the change and 1 after.

## Assumptions

- The 13 proposing roles are those with `song.propose` in their declared entries at the branch base. The test derives
  the list from the shipped report (roles that get the adversarial `approval_fields` step, which the probe runs only for
  roles that declare `song.propose`) rather than hard-coding it, and checks it holds 13 roles including
  `percussion_specialist`.
- The finding code list of the E36 analysis needs no change: it counts any finding code as a violation kind.
