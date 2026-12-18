# Feature Specification: Guides: Python in troubleshooting and SoundFont limits (MG-3530)

**Feature Branch**: `feat/mg-3529-3533-docs`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-3530 (source RP-756). AC-1: "The troubleshooting guide asks for no Python that a user does not
need." AC-2: "The SoundFont limits in the guide equal the limits in the code; a planted other number fails the docs
check."

## Background

The troubleshooting guide's "Build and test problems" item (in its short part and again in its reference part) tells
the reader to "Install Python and configure again" when some developer checks are missing. A person who only uses the
studio never needs Python; the sentence reads as an instruction to everyone. The professional guide's "Fallback
reasons" paragraph states two SoundFont playback limits: a SoundFont over 1 GiB is refused, and a FluidSynth library
older than 2.0 is refused. Nothing checks that these numbers stay equal to the limits the product enforces.

## Clarifications

### Session 2026-12-18

Autonomous run (lead-agent defaults, reversible):

- Q: Should the troubleshooting Python item be removed or reworded? → A: Reworded. People who build from source still
  need to know why developer checks are missing; the item is addressed to them and says the studio needs no Python.
- Q: Where does the check read the product's limits? → A: From the product header text that defines them (the size
  limit as a power of two in bytes and the minimum major version), so no product code changes and a change there is
  seen at once.
- Q: Which test set runs the check? → A: The gate's product documentation set (the same list as the other guide
  checks), so the gate catches a drift, not only the full suite.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A studio user is not told to install Python (Priority: P1)

A person who uses the studio (and does not build it) reads the troubleshooting guide. Nothing in it asks them to install
Python. A person who builds MidiGenesis from source reads that Python is needed only for optional developer checks.

**Why this priority**: AC-1; it removes a wrong instruction to every user.

**Independent Test**: read both copies of the "Build and test problems" item.

**Acceptance Scenarios**:

1. **Given** the troubleshooting guide, **When** a reader searches it for "Python", **Then** every mention is inside an
   item addressed to people who build from source, and says that the studio itself needs no Python.
2. **Given** the short part and the reference part of the guide, **When** both are compared, **Then** they say the same.

### User Story 2 - The SoundFont limits in the guide stay true (Priority: P1)

A person whose SoundFont or FluidSynth library is refused reads the professional guide's fallback reasons and finds the
same size limit and minimum version the studio enforces. If someone changes either number in the guide or in the code
without the other, the documentation check fails.

**Why this priority**: AC-2.

**Independent Test**: run the new documentation check on the real files (passes) and on planted copies with another
number (each fails).

**Acceptance Scenarios**:

1. **Given** the professional guide and the product's limits, **When** the check runs, **Then** it passes and names
   both limits it compared (size in GiB, minimum major version).
2. **Given** a planted guide copy that says another size (for example "over 2 GiB"), **When** the check runs on it,
   **Then** it fails and names the size limit.
3. **Given** a planted guide copy that says another minimum version (for example "older than 3.0"), **When** the check
   runs on it, **Then** it fails and names the version limit.
4. **Given** planted product limits with another size or version, **When** the check compares the real guide with them,
   **Then** it fails.
5. **Given** a guide copy with no limit statement at all, **When** the check runs, **Then** it fails (the statement is
   required, not optional).

### Edge Cases

- The guide's paragraph is wrapped over several lines; a statement split by a line break still counts.
- The size limit is stated in GiB in the guide and in bytes in the product; the check converts, so 1 GiB equals
  1073741824 bytes.
- The product limit could be changed to a size that is not a whole number of GiB; the check then fails with a message
  that the guide cannot state it in GiB, rather than passing by rounding.
- The minimum file size of a SoundFont (12 bytes, the header) is not stated in the guide; it is not a user-facing limit
  and stays out of scope.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Both copies of the troubleshooting guide's "Build and test problems" Python item MUST be addressed to
  people who build MidiGenesis from source, MUST say that the studio needs no Python, and MUST say the developer checks
  it enables are optional.
- **FR-002**: No other sentence of the troubleshooting guide may ask the reader to install or run Python.
- **FR-003**: A documentation check `docs.soundfont_limits` MUST compare the professional guide's SoundFont size limit
  ("over N GiB") and FluidSynth minimum version ("older than M.0") with the product's limits, and fail when either
  differs or either statement is missing.
- **FR-004**: The check MUST include planted cases (another size, another version, a missing statement, product limits
  changed) that each must fail for the check to pass.
- **FR-005**: The check MUST run in the gate's product documentation set (not only in the full suite).
- **FR-006**: No product code changes; the check reads the product's limits from its source text.

### Key Entities

- **SoundFont size limit**: the largest SoundFont file the studio loads (1 GiB today).
- **FluidSynth minimum version**: the oldest FluidSynth major version the studio uses (2 today).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 sentences in the troubleshooting guide ask a studio user for Python; 2 of 2 copies of the item say it is
  for people who build from source.
- **SC-002**: The check passes on the real files and rejects 5 of 5 planted cases.
- **SC-003**: The jargon check and the existing troubleshooting fact check pass with 0 findings.
- **SC-004**: The documentation file count is unchanged.

## Assumptions

- "A user" in AC-1 is a person who uses the studio, not a person who builds it; building from source keeps its
  optional Python developer checks.
- "The docs check" in AC-2 is a new, dedicated documentation check (no existing check reads these numbers).
- The check is a CMake script, like the existing `docs.bench_field_name`; the project's tooling rule (C++ and CMake)
  allows it.
