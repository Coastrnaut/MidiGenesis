# Feature Specification: Whole exit-code table of the provider, consent and budget commands (full-review residual near MG-685)

**Feature Branch**: `feat/r7-g005-privacy` (spec folder `specs/3304-mg-3304-full-review-residual-mg-685`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3304, full-review residual near MG-685. AC-1: Core consent evidence does not verify
entire exit-code table. [covered eng-e1-remainder-receipts:77]" Started under owner decisions 311 and 323 (group
R7-G005).

## Clarifications

### Session 2026-12-22

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: Which list is "the documented studio error-code list"? → A: The studio library's own documented code table (the
  one the studio core check already walks, with exits), not a new copy; the contract codes are checked against it.
- Q: Which source files does the code-literal census read? → A: The files that implement the provider, consent and
  budget command groups (`studio_provider*` in the studio command library); a literal is a quoted string starting
  `studio.consent.`, `studio.budget.` or `studio.provider.`; a literal ending in `.` or `_` is a family prefix and must
  match a documented family.
- Q: What happens if a real run disagrees with the contract? → A: The test fails; the product is changed only where the
  contract is unambiguous, and that change is named in the report; the gated MG-685 folder is never edited.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every documented error ends with its documented exit (Priority: P1)

An experiment runner scripts the `studio provider`, `consent` and `budget` commands and branches on their exit codes.
The MG-685 evidence checks exit 8 (consent) and a few others; the runner needs proof that the whole table holds: every
error code the command contract lists ends with the exit the contract gives it.

**Independent Test**: for every error code listed in the MG-685 command contract, the studio exit mapping gives the
documented exit; a planted mapping that moves one code to another exit is caught.

**Acceptance Scenarios**:

1. **Given** the contract's error list (usage 2, I/O 3, parse 4, refused 7, consent 8, budget 9, provider 10), **When**
   each code is mapped, **Then** each gets its listed exit.
2. **Given** a planted mapping that returns 7 for `studio.consent.required`, **When** the same oracle runs on it,
   **Then** it reports that code.

---

### User Story 2 - Every declared exit is reached by a real run (Priority: P1)

Each exit the provider, consent and budget commands declare (0, 2, 3, 4, 7, 8, 9, 10) is reached by at least one real
in-process run with mock or replay fixtures, and the run's exit equals the mapped exit of the error code it reports.

**Independent Test**: one run per exit; each run's exit is in the command's declared exits and equals the mapping of
its error code (0 with no error).

**Acceptance Scenarios**:

1. **Given** in-memory projects and the MG-685 mock fixtures, **When** the scripted runs execute, **Then** exits 0, 2,
   3, 4, 7, 8, 9 and 10 each occur at least once, each run's exit equals the mapping of its error code, and every exit
   is one the command declares.

---

### User Story 3 - No undocumented code (Priority: P2)

Every `studio.consent.*`, `studio.budget.*` and `studio.provider.*` code the command source can produce appears in the
documented studio error-code list (exactly, or through a documented family such as `studio.provider.*`).

**Independent Test**: a census of the code literals in the provider command source against the documented list; a
planted undocumented code would be reported.

### Edge Cases

- `studio.internal` (exit 1) is reached only by a handler failure, not by a provider command input; it is covered by
  the existing studio core check and named, not re-run.
- Exit 5 (validation) and 6 (export) are not declared by these commands; the test checks that none of their runs
  produce them.
- A family code (`studio.provider.<failure>`) is mapped through its family prefix.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every error code listed in the MG-685 command contract (the workspace code `ws.service.exists`
  included), the exit mapping MUST give the documented exit.
- **FR-002**: The same oracle MUST report a planted mapping that moves one listed code to another exit.
- **FR-003**: Each exit 0, 2, 3, 4, 7, 8, 9 and 10 MUST be reached by at least one in-process run of a provider,
  consent or budget command, using only the in-process mock and replay providers; exit 9 is reached both with no
  budget session and with an exhausted one.
- **FR-004**: Every run's exit MUST equal the mapping of its reported error code (0 when no error) and be one of the
  exits that command declares; no run exits 5 or 6.
- **FR-005**: Every consent, budget and provider code literal in the command source MUST be in the documented studio
  error-code list, directly or by family.
- **FR-006**: Zero outbound connections, 0 USD, no consent recorded without the explicit flag.

### Key Entities

- **Contract code row**: error code and documented exit.
- **Run case**: command line, expected exit, reported error code.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of contract-listed codes map to their documented exit; 1 of 1 planted mapping caught.
- **SC-002**: 8 of 8 declared exits reached by real runs; 0 runs whose exit differs from the mapping of their code.
- **SC-003**: 0 undocumented code literals in the command source.
- **SC-004**: 0 outbound connections, 0 USD.

## Assumptions

- The contract is `specs/685-mg-685-provider-consent-and-budget-commands-offline-def/contracts/studio-provider.md`
  (gated; read only, never edited). Its codes are copied into the test as a fixed table with a source note.
- The runs use the MG-685 fixtures in `tests/cli/studio/provider/fixtures` (ok, timeout and other mock scripts) and
  files written under the test's scratch folder; nothing is downloaded.
- The studio exit mapping and documented code list are the existing ones (MG-662); this feature changes no product
  code unless a run disagrees with the contract.
