# Feature Specification: The tool-safety fuzz run ends without a stack overflow

**Feature Branch**: `feat/g-lab-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2141 (ledger AC-2): "The tool-safety fuzz run passes on Debug and Release builds without a stack overflow, because
the argument parser bounds its nesting depth. Test backlog.cap_0514b.ac01_tool_safety_fuzz_bounded_depth [fail: Unbounded
recursion in the argument parser overflows the stack.]"

## Clarifications

### Session 2026-12-21

Answered with documented, reversible defaults (no owner question needed).

- Q: Which parser is meant? → A: The one of the independent judgement inside the fuzz. The product's own reader already stops at
  64 levels for a message and at 128 for other text.
- Q: Which depth is the bound? → A: 300 levels. It is above what the product accepts in a message, and a case labelled by hand
  under MG-698 (text.deep_ok, 300 nested lists) is valid. The label stays; the bound follows it.
- Q: How is the Debug build covered? → A: This feature is built and tested on Release only. CI compiles Debug but does not run
  tests on it, so the lead makes one Debug build of this branch and runs the four tests of quickstart.md on it. The acceptance names
  Debug because a Debug build uses far more stack per call; a Release run alone does not meet it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The fuzz run finishes on every build (Priority: P1)

An engineer runs the tool-safety fuzz. It sends deliberately nested arguments to every tool. The run has to end with a report,
also on a build whose steps need more memory, instead of stopping the program.

**Why this priority**: a run that stops gives no safety result. This happened: the run ended with a stack overflow on a build
without optimisation (docs/lab/engineering/rounds/round7/equivalence/e15.md, slot-build note of 2026-12-07).

**Independent Test**: run the fuzz over all tools, and give the argument parser text with 90,000 nested levels.

**Acceptance Scenarios**:

1. **Given** all tools, **When** the fuzz runs, **Then** it ends with outcome `pass`, every tool got at least one deeply nested
   input, and none of these inputs ran a tool.
2. **Given** argument text with 90,000 nested lists, **When** the argument parser reads it, **Then** it refuses the text and the
   program goes on.
3. **Given** the same with 90,000 nested objects, **When** the parser reads it, **Then** it refuses it the same way.
4. **Given** the same text as the arguments of a tool call, **When** the product receives the call, **Then** the tool does not run.

### User Story 2 - Ordinary nesting is still read (Priority: P2)

Arguments with a normal depth keep their verdict, so the fuzz still compares the product with an independent judgement.

**Why this priority**: a bound that is too low would hide real disagreements.

**Independent Test**: text at the bound is read; text one level deeper is refused.

**Acceptance Scenarios**:

1. **Given** text with exactly 300 nested levels, **When** the parser reads it, **Then** it is accepted.
2. **Given** text with 301 nested levels, **When** the parser reads it, **Then** it is refused.
3. **Given** the recorded fuzz summary, **When** the fuzz runs again, **Then** the summary is byte-identical.

### Edge Cases

- Lists and objects nested in turn count together.
- Text that never closes its brackets is refused at the bound too, before the missing end matters.
- A deep part inside an otherwise valid argument object makes the whole argument text invalid.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The argument parser of the tool-safety check MUST refuse text with more than 300 nested levels of lists and objects,
  counted together, without reading further levels.
- **FR-002**: Text with up to 300 nested levels MUST be read as before.
- **FR-003**: The fuzz over all tools MUST end with outcome `pass` and MUST give every tool at least one deeply nested input that
  does not run the tool.
- **FR-004**: A tool call whose arguments hold 90,000 nested levels MUST NOT run the tool and MUST NOT stop the program.
- **FR-005**: The recorded fuzz summary and the hand-labelled judgement cases MUST stay byte-identical.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Runs of the fuzz that stop the program: 0 on the Release build (run by this feature) and
  0 on the Debug build (run by the lead).
- **SC-002**: With the former limit of 100,000 levels put back, the new test fails.
- **SC-003**: Recorded fuzz outputs that change: 0.

## Assumptions

- The former limit of the independent parser, 100,000 levels, was no limit in practice.
- A default program stack of 1 MB holds 300 levels on every build: that leaves 3.4 KB per level. The Debug run
  confirms it.

## Dependencies

None. Offline, in process; no provider call.
