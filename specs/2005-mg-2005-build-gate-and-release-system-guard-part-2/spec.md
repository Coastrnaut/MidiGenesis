# Feature Specification: The architecture check finds indirect forbidden dependencies

**Feature Branch**: `feat/g-leftovers`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2005 (build, gate and release, system: guard, part 2; source CAP-0433; nearest MG-143, MG-1107, MG-648).
Ledger AC-2: the architecture checker detects a forbidden dependency reached through an intermediate header or target,
not only one written directly in the source text. Test `governance.architecture_indirect` [fail: a forbidden include
reached through a helper header passes].

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), open to the lead's review.

- Q: What happens to headers that come in through an approved include exception? → A: They are followed and printed as notes; the check does not fail for them (FR-005).
- Q: Is the indirect rule part of the existing check or a separate one? → A: Part of it: `governance.architecture` judges the present repository with it too; `governance.architecture_indirect` runs the planted cases and then the repository (FR-001, FR-007).
- Q: How many findings does one forbidden include in a helper give when many files use the helper? → A: One per rule, with the shortest chain; the first file in path order wins among equals (FR-002, FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A helper header cannot hide a forbidden include (Priority: P1)

A maintainer adds a small helper header that includes a GUI or network header, and a source file of the
composition core includes the helper. The core now depends on the GUI, although no core file names it. The gate must
refuse the change and say how the core got there.

**Why this priority**: it is the acceptance criterion; today this change passes the check.

**Independent Test**: plant a small tree with a core file, a helper outside every checked layer and a forbidden
include in the helper; run the check on it.

**Acceptance Scenarios**:

1. **Given** a core file that includes a helper and the helper includes a forbidden header, **When** the architecture
   check runs, **Then** it fails and one line names the rule, the core file and line, the forbidden header, and the helper
   with its line.
2. **Given** two or more helpers in a row, **When** the check runs, **Then** it fails and the line lists every helper of
   the chain in order.
3. **Given** a helper chain with no forbidden header, or two helpers that include each other, **When** the check runs,
   **Then** it ends and passes.
4. **Given** the present repository, **When** the check runs, **Then** every indirect violation it finds is reported as
   a failure; none is added to an allow-list by this feature.

---

### User Story 2 - A helper target cannot hide a forbidden link (Priority: P2)

A maintainer links a checked program to a helper library, and the helper library to the GUI, or writes the link in a
conditional form. The check must see the GUI library behind the helper.

**Why this priority**: the check already follows plain links between targets; the conditional and renamed forms are the
gap.

**Independent Test**: plant build files with a helper library, a renamed library and a conditional link, each leading to
a forbidden library.

**Acceptance Scenarios**:

1. **Given** a checked target linked to a helper target that links a forbidden library, **When** the check runs, **Then** it
   fails and names the checked target and the forbidden library.
2. **Given** the forbidden library is named inside a conditional link expression, or reached through a second name
   (alias) of a target, **When** the check runs, **Then** it fails in the same way.

---

### User Story 3 - An approved exception stays visible (Priority: P3)

A few files have an approved exception to include one named service header. That header brings further headers with
it. The maintainer must be able to see what the exception really lets in.

**Independent Test**: plant the approved file with the approved header, whose own includes name a forbidden header.

**Acceptance Scenarios**:

1. **Given** an approved file and header, **When** the check runs, **Then** it passes and prints one note line per
   forbidden header that comes in through the exception.
2. **Given** a file without the exception that reaches the same header through a helper, **When** the check runs,
   **Then** it fails.

### Edge Cases

- A helper that itself lies in the same checked layer: its forbidden include is already reported directly and is not
  reported a second time.
- An include written only in a comment or a string is not an include.
- An include that names no file of the repository (system and library headers) is judged by its name and not followed.
- An include whose place cannot be told apart between several files of the repository: all of them are followed, so
  nothing is missed.
- Includes behind a condition of the preprocessor count, whatever the condition says.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The architecture check MUST follow the includes of every file of a checked layer through repository files
  outside that layer, any number of them, and MUST fail when a header forbidden for the layer is reached.
- **FR-002**: Each indirect finding MUST name the rule, the first file of the layer and its line, the forbidden header,
  and each intermediate file in order, the last with its line. One forbidden include in one intermediate file gives one
  finding per rule: the shortest chain, and the first file in path order among chains of the same length.
- **FR-003**: The link rules MUST follow targets through conditional link expressions and through alias names.
- **FR-004**: The existing direct findings, their text, the allow-lists and the rule file MUST NOT change.
- **FR-005**: What an approved include exception brings in MUST be printed as notes with the same detail as a finding;
  notes MUST NOT change the result, and a note MUST NOT appear for a header also reached without the exception (that is a finding).
- **FR-006**: The check MUST end on include cycles and MUST give the same output for the same tree.
- **FR-007**: The product gate MUST run `governance.architecture_indirect`, which runs the planted indirect cases and then
  the check of the present repository.

### Key Entities

- **Finding**: rule, first file and line, forbidden dependency, chain of intermediate files.
- **Note**: the same content for a chain that begins with an approved exception.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted indirect cases (one helper, a chain of helpers, conditional link, alias link, helper
  link, exception used elsewhere) are refused, and 100% of the planted allowed cases pass.
- **SC-002**: With the former behaviour put back, `governance.architecture_indirect` fails.
- **SC-003**: The result for the present repository is known: the number of indirect violations and notes is recorded in
  quickstart.md, and every violation is listed for the lead.
- **SC-004**: The former planted cases of the architecture check give the same results.

## Assumptions

- Links are read from the plain build files, as before. Links set in other ways are covered by the separate check that
  runs when the build is configured (`build.qt_free_core_guard`).
- The rule for exceptions (follow, print, do not fail) is a reversible lead-reviewable default: the approval of MG-1196
  names one header, which cannot be used without what it includes; hiding the rest would hide a fact.
- This feature reads repository text only. It sends nothing and starts no other program.
