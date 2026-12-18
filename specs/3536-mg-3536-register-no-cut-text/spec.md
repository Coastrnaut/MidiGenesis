# Feature Specification: The generated red-team register shows whole verdicts and titles

**Feature Branch**: `feat/mg-3536-3537` (folder `specs/3536-mg-3536-register-no-cut-text`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3536 (source RP-650). The paper's generator (`docs/lab/paper/tools/integrate.py`, research-owned) wrote
the red-team register (`docs/lab/paper/redteam-register.md` and `.json`) with titles, findings and verdict previews
cut at a fixed length, often mid-word. AC-1: no verdict or title in the generated register is cut. AC-2: the header
line "report only, never counted" is there; two runs give the same bytes. Research delivered the change on
research/paper (commit 7593af560, RP-650, "Closes MG-3536"). MG-1116 and MG-1017 later move or replace the script.

## Clarifications

### Session 2026-12-18

- Q: How is "not cut" decided for a title or verdict? → A: Against the source: each register title and verdict text
  must equal (JSON) or appear whole with only `|` and line breaks folded (Markdown) its text in the claim files; a
  length limit is not used as the test.
- Q: Does engineering add a registered CTest for the register? → A: No. The generator and its self-check are
  research-owned under docs/lab/paper, which engineering's checks no longer read (phase 2 D3); the verification is a
  recorded offline run kept in quickstart.md, and MG-1116/MG-1017 decide the script's later home and checks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reviewer reads a whole title and verdict (Priority: P1)

A reviewer opens the red-team register to see which contrary works were raised against a claim and how each was
judged. Before the change, 163 of the 547 contrary-work titles in the current register were cut short, as were long
findings and verdict texts, so the reviewer had to open the source file to learn what a row meant. After the change
every row carries the whole title and the whole verdict text.

**Why this priority**: the register is the evidence viewer for the red-team side of the paper; a cut text hides what
was judged.

**Independent Test**: regenerate the register from the paper's current claim files and compare each row's title and
verdict text with the claim files: every one appears whole.

**Acceptance Scenarios**:

1. **Given** the paper's claim files, **When** the register is generated, **Then** every contrary-work title in the
   JSON register equals the title in its claim file, and appears whole (with line breaks and the table bar `|`
   folded to a space and `/`) on one Markdown table line.
2. **Given** a verdict (review status) or finding longer than the old cut length, **When** the register is generated,
   **Then** it appears whole.

---

### User Story 2 - The register still says what it is and is stable (Priority: P1)

A reader must not mistake the register for counted evidence, and a reviewer comparing two revisions must not see
noise.

**Independent Test**: generate the register twice from the same inputs and compare the bytes; read its first line.

**Acceptance Scenarios**:

1. **Given** a generated register, **When** a reader opens the Markdown file, **Then** its first line contains
   "report only, never counted".
2. **Given** the same inputs, **When** the register is generated twice, **Then** both Markdown files and both JSON
   files are byte-identical.

---

### User Story 3 - Counting is untouched (Priority: P2)

**Independent Test**: generate the counted outputs (the evidence register and the claim-evidence matrix) with the
generator before and after the change on the same inputs and compare.

**Acceptance Scenarios**:

1. **Given** the same claim and review files, **When** the counted outputs are generated before and after the change,
   **Then** they are byte-identical.

### Edge Cases

- A title or verdict holds the table bar `|` or a line break: it is kept whole on one table line, with `|` shown as
  `/` and line breaks as spaces; the JSON keeps the original text.
- An entry has no title: the work key stands in, as before.
- No verdict: shown as `-`, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The generated register MUST NOT shorten any contrary-work title, finding or verdict text (AC-1).
- **FR-002**: The Markdown register's first line MUST contain "report only, never counted" (AC-2).
- **FR-003**: Two runs on the same inputs MUST give byte-identical Markdown and JSON registers (AC-2).
- **FR-004**: The counted outputs (evidence register, claim-evidence matrix) MUST be unchanged by this feature.
- **FR-005**: The change lives in research-owned files on research/paper (delivered in 7593af560). Engineering MUST
  NOT re-implement or cherry-pick those files onto an engineering branch (lead decision 2026-12-18); this feature
  records the delivery and verifies it.
- **FR-006**: No registered CTest is added (Clarifications). Verification MUST run offline, with `python -I`, on a scratch checkout of research/paper, with no
  network call, no provider spend and no write to the repository.
- **FR-007**: MG-3536 is recorded only from a gate whose revision contains research/paper commit 7593af560.

### Key Entities

- **Red-team register**: the generated report (Markdown and JSON) of contrary works per claim, with stance, verdict
  (review status), reviewers and answer tallies; report only, never counted.
- **Claim files**: the paper's per-claim evidence files that the generator reads.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 of the 547 contrary-work titles in the current register are cut (163 were before the change).
- **SC-002**: 0 verdict texts or findings are cut.
- **SC-003**: two runs give identical bytes for both register files.
- **SC-004**: the counted outputs are byte-identical before and after the change.

## Assumptions

- "Verdicts" in the ledger row means the review-status text and finding text the generator previewed; the ledger's
  counts (98 verdicts, 189 titles) came from an earlier register; the current inputs give 163 cut titles and no
  verdict longer than the old cut, which is what is measured here.
- research/paper 306462d32 (2026-12-18) is the verification revision; it contains 7593af560.
- The verification scripts are scratch files, not committed; the results and commands are kept in quickstart.md.
