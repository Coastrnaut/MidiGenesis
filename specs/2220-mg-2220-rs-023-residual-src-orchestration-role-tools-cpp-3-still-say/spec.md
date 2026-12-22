# Feature Specification: Correct the MG-375 benefit claim in the role tool sets (MG-2220)

**Feature Branch**: `feat/r7-g131-roles`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2220. RS-023 residual: the source comment at src/orchestration/roles/role_tools.cpp:3
still says 'MG-375 measured a benefit of read/analyze tools plus a draft check with a real model'. Correct the claim to
what the evidence supports, check the source, public headers and public docs for the same claim, and make no new benefit
claim. AC-1: test backlog.cap_0579.ac01 passes when no source file says MG-375 measured a benefit; a planted copy with
the old comment restored fails."

## Clarifications

### Session 2026-12-21

- Q: Should the generated role tool set document's sentence "the owner-approved MG-375 rerun ... motivates the sets" also be rewritten? → A: No: it already says real-model benefit is not claimed, and the document and its golden must stay byte-identical (FR-007).
- Q: Should the claim check also search the documentation and lab records? → A: It searches src/ and include/ only (the acceptance's scope); public docs are reviewed once by hand in this feature (FR-005), and lab records that quote the ledger row stay as records.
- Q: Does the check need a build of the product to run? → A: No: it reads files only, so it runs without the product binaries and on every platform.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The code states only what MG-375 measured (Priority: P1)

A musician or contributor reading why each assistant role gets its tools finds a sentence that matches the recorded
MG-375 evidence: the scripted comparison validated the measuring harness and showed the extra token cost of tool turns;
the real runs showed that the models do call the read and analyze tools when asked to check their draft (520 tool calls
for Claude at medium effort, 391 for local Qwen, every window merged in both variants); no musical quality benefit of
tool use was measured. The tool sets are therefore described as a documented starting point, not as a measured
improvement.

**Why this priority**: a false benefit claim in the product misleads readers and the paper's claim audit (RS-023).

**Independent Test**: search the source and public headers for the phrase "measured a benefit" (any letter case); there
is no hit, and the corrected sentence names what was measured and that no quality benefit was measured.

**Acceptance Scenarios**:

1. **Given** the source tree, **When** the claim check runs, **Then** it finds no file under the source or public header
   folders containing "measured a benefit" and reports how many files it searched.
2. **Given** a planted copy of the role tool set source with the old sentence restored, **When** the claim check runs on
   that copy, **Then** it fails and names the file and line.
3. **Given** the corrected comment, **When** it is read, **Then** it states the measured facts (tool calls happen, the
   harness works, tool turns cost tokens) and says that no quality benefit was measured.

---

### User Story 2 - Nothing else changes (Priority: P2)

The correction is wording only: role tool sets, prompts, outputs and the generated role tool set document stay exactly
as they are.

**Why this priority**: the residual is a claim fix, not a behaviour change.

**Independent Test**: the existing role tool set document check (generated document equals the committed one) still
passes with the committed file unchanged.

**Acceptance Scenarios**:

1. **Given** the change, **When** the role tool set document is regenerated, **Then** it is byte-identical to the
   committed document.

### Edge Cases

- The phrase appears with a different letter case ("Measured a benefit"): the check still finds it.
- Other comments say "no benefit is claimed until measured": these are correct and stay; the check looks only for the
  positive phrase "measured a benefit".
- Public documentation (docs/ outside docs/lab, README) repeats the claim: it is corrected the same way; historical lab
  records under docs/lab quoting the ledger row are records, not claims, and stay unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The role tool set source MUST describe MG-375's result only as measured: the scripted comparison validated
  the harness and the token cost of tool turns; the real runs recorded tool calls (Claude 520 at medium effort, Qwen 391)
  with every window merged; no musical quality benefit was measured.
- **FR-002**: No file under the source folder or the public header folder MUST contain the phrase "measured a benefit" in
  any letter case.
- **FR-003**: A check named `backlog.cap_0579.ac01`, reading files only (no product binary), MUST search the source and public header folders, pass when there is
  no hit, and fail naming the file and line when there is one.
- **FR-004**: The check MUST have a planted-fault mode that runs on a temporary copy containing the old sentence and
  passes only when the check rejects that copy.
- **FR-005**: The public documentation (docs/ outside docs/lab, and the top-level README) MUST NOT claim that MG-375
  measured a benefit of tool use.
- **FR-006**: The change MUST NOT add any new claim that tool use improves songs.
- **FR-007**: Role tool sets, prompts, outputs and the generated role tool set document MUST stay byte-identical.

### Key Entities

- **Benefit claim**: a sentence stating that a measurement showed tool use helps; here the forbidden phrase is
  "measured a benefit".
- **MG-375 evidence**: the recorded results in the round 3 measured results and the round 4 handoff.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 hits for "measured a benefit" (any case) under the source and public header folders.
- **SC-002**: The planted copy with the old sentence is rejected in 1 of 1 runs, with the file and line named.
- **SC-003**: The generated role tool set document is byte-identical (0 changed bytes).
- **SC-004**: 0 new statements that tool use improves music in the changed files.

## Assumptions

- The source folder is `src/` and the public header folder is `include/`; tests and lab records are out of scope.
- The MG-375 numbers come from docs/lab/engineering/rounds/round3/performance/measured-results.md and
  docs/lab/engineering/rounds/round4/handoff.md; the corpus was later lost (X38), so no new measurement is made.
- MG-3126 (a later review id asking the same grep) is a separate ledger row; this feature's check also satisfies its
  oracle, which the lead may record separately.
- Owner decisions 311 and 323 start this id; no person, provider or spend is needed.
