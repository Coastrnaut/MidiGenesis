# Feature Specification: Song factory rebuild and run decisions as recorded events (MG-3672)

**Feature Branch**: `feat/mg-3653-factory-core`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 200 (2026-12-17), full parity with the harness (parity rows 149 and 155; gap G-1 part b). Predecessor: MG-3659 (per-song record).

## Background

Two harness practices changed songs or runs outside any record:
- **A bulk rebuild.** A one-time script rebuilt the MIDI of 92 delivered songs after a builder fix (late pitch-bend resets, "fix_bends"). It rebuilt a song only when its MIDI hash still matched the index, updated the copies and the index hash, and appended a line to the notes. The record of what changed and why lived in a log file beside the script.
- **Run decisions.** Rules a person relied on (guard thresholds, holds, exemptions, builder tolerance changes) were written by hand in a decisions file, with no link to the songs or the run.

This feature adds `midigenesis factory rebuild`, which regenerates a song's MIDI from its recorded chart with the product's named builder and appends a `rebuild` event to the song's record (MG-3659). It also adds a run-level decision log, so run decisions are hash-chained recorded events with an author and a reason.

## Clarifications

### Session 2026-12-17

- Q: Which builder versions can a rebuild use? → A: Only the product's current chart builder, named by its timing rules id (`mgchart-timing/1` today). The command refuses any other name with `factory.rebuild_builder`, so a record never claims a builder that did not run. (Lead decision, reversible.)
- Q: When may a song be rebuilt? → A: Only when its record checks clean for the chart and the MIDI: the chart and the MIDI on disk must equal their last recorded hashes. Otherwise it is refused with `factory.record_mismatch` and nothing is written (the harness's "rebuild only if the hash matches the index"). (Lead decision, reversible.)
- Q: What if the rebuilt MIDI is byte-identical? → A: Nothing is rewritten, and the `rebuild` event is still appended with before equal to after and `data.changed` false, so a bulk rebuild shows every song it looked at. (Lead decision, reversible.)
- Q: Where do run decisions live? → A: In the run folder as `decisions.jsonl`: `mg.factory.event/1` lines of kind `decision`, hash-chained from a fixed anchor (the sha256 of the text `mg.factory.decisions/1`), checked by `factory decision check`. A decision may cite an owner decision (`data.ref`). (Lead decision, reversible.)
- Q: Are copies and indexes (the harness's other files) updated? → A: Not by this command. The rebuild writes the song folder's MIDI and the event; delivery copies and the index are the delivery step's work (MG-3658), which reads the record. (Lead decision, reversible.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rebuild a song's MIDI under a named builder (Priority: P1)

After a builder fix, an operator rebuilds a song's MIDI from its recorded chart. The record shows who rebuilt it, why, with which builder, and the MIDI hash before and after.

**Why this priority**: The parity gap: a bulk rebuild must leave a per-song recorded event, not a side log.

**Independent Test**: Create a song record with a chart and a MIDI built from it, change the MIDI to a stale build, record it, run the rebuild, and check the event, the new MIDI and a clean record check.

**Acceptance Scenarios**:

1. **Given** a song record whose chart and MIDI match their recorded hashes, **When** `factory rebuild` runs with the current builder, a reason and an author, **Then** the MIDI is rewritten from the chart, a `rebuild` event names the MIDI's before and after hashes, the chart hash, the builder and the reason, and `factory record check` passes.
2. **Given** a MIDI that already equals the rebuild, **When** the rebuild runs, **Then** the file is not rewritten and a `rebuild` event records `changed: false`.
3. **Given** a MIDI changed on disk without an event, **When** the rebuild runs, **Then** it is refused with `factory.record_mismatch` and nothing is written.

---

### User Story 2 - Refusals (Priority: P1)

**Why this priority**: A rebuild must never claim a builder that did not run or overwrite unrecorded work.

**Independent Test**: Plant each fault and check the code; nothing is written.

**Acceptance Scenarios**:

1. **Given** `--builder` naming any builder other than the current one, **When** the rebuild runs, **Then** it is refused with `factory.rebuild_builder`.
2. **Given** a chart that no longer reads (an error), **When** the rebuild runs, **Then** it is refused with `factory.rebuild_chart` and nothing is written.
3. **Given** a record with a broken chain, **When** the rebuild runs, **Then** it is refused with `factory.record_chain`.

---

### User Story 3 - Run decisions as recorded events (Priority: P2)

An operator records a run decision (a guard threshold, an exemption, a builder tolerance change) with its author, reason and value; the run's decision log is hash-chained and checked.

**Why this priority**: Parity row 155; decisions a person relied on must be recorded, but no song output depends on this log directly.

**Independent Test**: Append two decisions, check the log; edit a line and check it fails.

**Acceptance Scenarios**:

1. **Given** a run folder, **When** `factory decision add RUN --rule likeness.threshold --value 0.90 --author owner --reason "..." [--ref "decision 121"]` runs twice, **Then** `decisions.jsonl` holds two chained decision events and `factory decision check RUN` passes.
2. **Given** an edited, deleted or reordered decision line, **When** the log is checked, **Then** it fails with `factory.record_chain`.
3. **Given** a decision value holding a secret-looking string, **When** it is added, **Then** it is refused with `factory.record_secret`.

### Edge Cases

- The chart and MIDI paths are relative to the song folder and follow the MG-3659 path rule.
- A MIDI path not yet in the record (first build) is allowed only when the file is absent; the event then shows before `absent`.
- A rebuild with an empty reason is refused (`factory.record_schema`): the reason is the point of the event.
- A chart with warnings rebuilds; the warnings are counted in the event's data.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis factory rebuild DIR --chart REL --midi REL --dialect funk|industrial --builder ID --author-kind person|tool|agent --author NAME [--author-version V] [--session S] --reason TEXT [--credit TEXT]` MUST regenerate the MIDI from the chart with the product's chart builder.
- **FR-002**: The builder id MUST equal the current builder's timing rules id; any other is refused with `factory.rebuild_builder`.
- **FR-003**: Before writing, the record MUST have no chain or schema problem, and the chart and MIDI on disk MUST equal their last recorded hashes (an unrecorded MIDI only when absent); otherwise `factory.record_chain`, `factory.record_schema` or `factory.record_mismatch`, with nothing written.
- **FR-004**: A chart with a read or build error MUST be refused with `factory.rebuild_chart`, nothing written.
- **FR-005**: The MIDI MUST be written atomically only when the bytes differ; then a `rebuild` event MUST be appended naming the MIDI (before, after) and the chart (unchanged), with data {builder, chart_sha256, dialect, changed, warnings}.
- **FR-006**: `midigenesis factory decision add RUN --rule R --value V --author-kind K --author NAME --reason TEXT [--ref TEXT]` MUST append one `decision` event to `RUN/decisions.jsonl`, chained from the anchor sha256("mg.factory.decisions/1"), refusing secrets (`factory.record_secret`).
- **FR-007**: `midigenesis factory decision check RUN` MUST verify the chain (seq, prev, own hash, canonical line, cut line) and report `factory.record_chain` problems, exiting 5 when there are any; `factory decision show RUN` MUST list the decisions.
- **FR-008**: Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 refusal. No command contacts a provider or the network.

### Key Entities

- **Rebuild event**: an MG-3659 event of kind `rebuild` with the builder id and the chart hash.
- **Decision log**: a run folder's `decisions.jsonl`, chained `decision` events (rule, value, optional ref).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A stale MIDI is rebuilt, the record checks clean, and the event's after hash equals the sha256 of the rebuilt file.
- **SC-002**: Each planted fault (unknown builder, unrecorded MIDI change, broken chain, unreadable chart) is refused with its code and leaves every file byte-identical.
- **SC-003**: A decision log with two entries checks clean; one edited line makes it fail.

## Assumptions

- The chart builder is deterministic; the same chart and builder give the same MIDI bytes.
- Delivery copies and indexes are outside this feature (MG-3658).
- Tests use synthetic charts and records only.
