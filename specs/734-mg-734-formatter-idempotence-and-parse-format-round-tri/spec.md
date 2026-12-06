# Feature Specification: Formatter idempotence and parse-format round-trip property suite

**Feature Branch**: `feat/mg-682-735-mgl-quality`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-734 (R6-168), preamble S1. Formatter idempotence and parse-format round-trip property suite. Why: theme T28; informs paper reasons C01-R2, C03-R4, C20-R1 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the formatter is idempotent and every representation change round-trips, measured at scale rather than asserted (C01-R2, C03-R4). Basis: Hanford 1970, doi:10.1147/sj.94.0242; Purdom 1972, doi:10.1007/BF01932308; Godefroid, Kiezun & Levin 2008, doi:10.1145/1375581.1375607; Aschermann et al. 2019, doi:10.14722/ndss.2019.23412. Acceptance scenarios: All five properties hold on the R6-004 songs, the MGL examples (`mgl examples`) and 5,000 generated sentences in ctest; a planted formatter bug (dropped REGISTER on reformat, test build only) is found and shrunk to one track. Failure that must be detectable: Any property fails on a valid document without a recorded counterexample."

**Ledger scope**: One checker for the five properties the formatter contract states or implies: P1 format(format(x)) == format(x) byte for byte; P2 parse(format(parse(x))) equals parse(x) as AST (source locations ignored); P3 compile(format(x)) gives the same SMF sha256 as compile(x) for the same seed; P4 text -> JSON -> text equals the canonical text; P5 patch apply then format equals format then patch apply; each failure is minimised (delta debugging over statements and items) and stored as a counterexample with its seed. Acceptance: `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_roundtrip_properties|core\.r6_mgl_roundtrip_shrink)"` passes. Predecessors MG-726, MG-651, MG-652.

## Clarifications

### Session 2026-12-05

- Q: What does AST equality mean for P2 and P4? → A: Structural equality of the canonical AST JSON with source locations removed (FR-002).
- Q: How are comments handled? → A: Canonical form drops comments by contract; P1-P4 compare after that documented normalisation (Edge Cases).
- Q: What happens to failures in product code? → A: Recorded with counterexamples; product fixes are separate scoped bugs, not part of this feature (Edge Cases, FR-008).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The formatter's round-trip contract is measured on real and generated documents (Priority: P1)

An experiment runner or maintainer runs the property suite and learns, for every valid input document, whether the five round-trip properties hold: P1 formatting is idempotent byte for byte; P2 parsing the formatted text gives the same document as parsing the input (source locations ignored); P3 compiling the formatted text gives the same MIDI file hash as compiling the input with the same seed; P4 text to JSON to text gives the canonical text; P5 applying a transaction patch and then formatting gives the same text as formatting first and then applying the same patch. The input set is the 24 R6-004 songs, every MGL example of `mgl examples` and 5,000 valid sentences from the MG-726 grammar generator.

**Why this priority**: C01-R2 and C03-R4 claim the text form is a faithful, canonical representation; a property that fails on any valid document breaks that claim.

**Independent Test**: `core.r6_mgl_roundtrip_properties`.

**Acceptance Scenarios**:

1. **Given** the 24 R6-004 songs, the MGL examples and 5,000 generated valid sentences, **When** the suite runs, **Then** every property holds on every document that loads, and the report lists per property the number of documents checked, held and failed (0 failed).
2. **Given** a document a property does not apply to (for example P3 on a plan over the compile note limit, P5 on a plan without tracks), **When** the suite runs, **Then** the document is counted as skipped for that property with the reason, never as held.
3. **Given** an input that does not load (negative case), **When** the suite runs, **Then** it is counted as not valid and no property is scored on it.
4. **Given** the same seed twice, **When** the suite runs, **Then** the report is byte-identical.

---

### User Story 2 - Every failure becomes a minimal, stored counterexample (Priority: P1)

When a property fails, the maintainer receives the smallest failing document the suite can find (delta debugging over statements and block items) with its property, its seed and the original input hash, written as a counterexample file, so the bug can be reproduced and fixed as a separate scoped change.

**Why this priority**: a failure without a recorded counterexample is the detectable failure of this feature.

**Independent Test**: `core.r6_mgl_roundtrip_shrink`.

**Acceptance Scenarios**:

1. **Given** a planted formatter bug in a test build only (the formatter drops REGISTER on reformat), **When** the suite runs over the R6-004 songs, **Then** P1 or P2 fails on a song with a REGISTER item and the shrunk counterexample keeps exactly one track (with its REGISTER) and no other statement that is not needed for the failure.
2. **Given** the shrunk counterexample, **When** the property is re-checked on it, **Then** it still fails, and removing any one more statement or item makes it pass (1-minimal).
3. **Given** a failing case, **When** the counterexample is recorded, **Then** it carries the property id, the seed, the sha256 of the original input and the minimised text; the sample counterexample of the planted bug is committed under `tests/r6/mgl/roundtrip/counterexamples/`.
4. **Given** no planted bug, **When** the suite runs over the R6-004 songs and the examples, **Then** no counterexample is produced; over the generated sentences every failure has a counterexample recorded in `tests/r6/mgl/roundtrip/counterexamples/recorded-product.json`, and a recorded entry that no longer fails is reported stale.

### Edge Cases

- Comments: canonical text drops comments by contract; P1 to P4 compare after that documented normalisation (the input's comments are not expected to survive).
- Documents whose compile is refused by the note limit are skipped for P3 and P5 with the reason, not failed.
- A document with no track skips P5; P5 uses one deterministic `adjust_track` patch on the first track.
- Product bugs found by the suite are recorded with counterexamples in `tests/r6/mgl/roundtrip/counterexamples/recorded-product.json`; product fixes are separate scoped changes. First run (2026-12-06): 7 generated inputs fail P1, P2 and P4 because an IN-section override may name a theme with a keyword (BEAT, BPM, LENGTH): the parser accepts it and the formatter refuses it (`mgl.fmt.unrepresentable`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The suite MUST check P1..P5 on every valid input of the three input sets (24 R6-004 songs, every `mgl examples` plan, 5,000 MG-726 generated valid sentences at a fixed seed).
- **FR-002**: AST equality for P2 and P4 MUST be structural equality of the canonical AST JSON with source locations removed.
- **FR-003**: P3 MUST compare the sha256 of the Standard MIDI File bytes compiled with the same seed and limits.
- **FR-004**: P5 MUST apply the same transaction patch (an `adjust_track` on the first track) to the project built from the input and to the project built from its canonical text, then compare the formatted plans byte for byte.
- **FR-005**: Every failure MUST be minimised by delta debugging over top-level statements and block items to a 1-minimal document that still fails the same property, and recorded with property, seed, input sha256 and minimised text.
- **FR-006**: The report MUST list per property and per input set the counts checked, held, failed and skipped (with reasons), deterministically for a seed.
- **FR-007**: A planted formatter bug (dropped REGISTER) MUST be injectable in the test only, through a test hook, and never in product code paths.
- **FR-008**: The suite MUST stay offline (zero outbound connections, 0 USD), add no exit code and change no formatter, parser or compiler behaviour; it lives in the Qt-free core; committed evidence holds only fixture or generated MGL text (no credentials, user paths or private data).

### Key Entities

- **Property result**: property id (P1..P5), input set, counts checked/held/failed/skipped, skip reasons.
- **Counterexample**: property id, seed, input sha256, minimised text, statement count before and after shrinking.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 property failures over the 24 songs and all examples, and 0 failures without a recorded counterexample over the 5,000 generated sentences (recorded product failures are listed in `tests/r6/mgl/roundtrip/counterexamples/recorded-product.json`; stale entries fail the test).
- **SC-002**: The planted bug is found and shrunk to a document with exactly one track.
- **SC-003**: Shrunk counterexamples are 1-minimal (no single statement or item can be removed while the failure remains).
- **SC-004**: Two runs with the same seed give identical reports.

## Assumptions

- The MG-726 generator in valid mode is the source of generated sentences (seed 20261203); 5,000 sentences are drawn in ctest.
- "Patch" in P5 is the MGL transaction patch (`mgl_patch`), the edit format agents use.
