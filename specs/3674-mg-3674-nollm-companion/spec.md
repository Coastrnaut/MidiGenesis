# Feature Specification: No-LLM conformance companion, generator and fixtures

**Feature Branch**: `feat/mg-3673-factory-next`
**Created**: 2026-12-17
**Status**: Draft
**Input**: MG-3674 (ledger AC-1..AC-3), owner decision 209, and the boundary agreed with research and relayed by the
lead on 2026-12-17. Engineering builds the generator, the fixtures and the runner. Research owns the frozen expected
outcomes and the adjudicator.

## Background

Research compares what the product does with a chart against what the chart says, without any language model. To do
that it needs:

- many small charts that exercise every chart directive;
- a manifest saying what each chart contains;
- a record of what the product did with each chart.

The expected outcomes are research's alone. If engineering wrote them, the product would be grading its own work.

## Clarifications

### Session 2026-12-17

- Q: How is each chart's seed made from the set seed? → A: The chart seed is the splitmix64 value of (set seed + chart
  number). A single chart can therefore be regenerated alone, and research can quote it. (Lead decision, reversible.)
- Q: What does "generator sha" hash? → A: The sha256 of the generator's own description text: its id, its version, and
  the catalogue with every rule and value list. Any change to what is generated changes it. The build commit is
  recorded beside it. (Lead decision, reversible.)
- Q: How are dialect and version chosen? → A: Chart k (from 1) takes pair (k-1) mod 6 in the order funk 1, funk 2,
  funk 3, industrial 1, industrial 2, industrial 3. Six charts therefore cover every pair. (Lead decision, reversible.)
- Q: How is full directive coverage guaranteed for small counts? → A: Each chart carries every directive type that is
  in place for its dialect and version, with seeded values. Charts of alternate rounds also carry every
  out-of-place type, marked `in_place: false`. Coverage does not depend on chance. (Lead decision, reversible;
  revised at implement time, because any error in a chart makes extract refuse it, so edits need clean charts.)
- Q: What does the runner record for a chart the reader refuses? → A: Every stage still runs on the chart, and the
  runner records whatever the product returns at that stage. A refusal code is a product report. A stage is
  `no product report` only when it could not start, because the stage it needs gave nothing: the write after a
  refused extract. (Lead decision, reversible.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Generate the fixture set (Priority: P1)

A researcher runs one command with a seed and a count. It writes that many charts and one manifest into an empty
folder. The charts cover:

- every directive type;
- both dialects and all three chart versions;
- the agreed boundary cases.

Each chart also comes with seeded edit plans.

**Independent test**: Generate twice with the same seed and count into two folders. Every file is byte-identical. The
manifest lists every chart with its sha256, its dialect and version, and its directives. The union of the directive
types covers the whole catalogue.

**Acceptance scenarios**:

1. **Given** seed S and count N, **when** the set is generated, **then** the folder holds N chart files and
   `manifest.json`, and generating again gives the same bytes.
2. **Given** any count of at least 6, **when** the set is generated, **then** each of the six dialect and version pairs
   occurs, and every directive type in the catalogue occurs in at least one chart.
3. **Given** a non-empty output folder, **when** generation is asked, **then** it is refused and nothing is written.

### User Story 2 - Record what the product does (Priority: P1)

After research has posted the hash of its frozen expected outcomes, a researcher runs the runner on a fixture folder.
The runner gives each chart to the product:

- the reader;
- the expansion;
- the chart check;
- chart-write, for each of the chart's edit plans;
- MIDI export.

It records what the product reported: the diagnostics with their codes and phases, the export sha256, and each edit's
result. Where the product gives no report, the record says `no product report`.

**Independent test**: Run on a small set from a separate test seed with a test outcome hash. Every chart has a row.
Each row holds either the product's codes or `no product report`. The runner refuses a missing or malformed outcome
hash and an output folder that is not empty.

**Acceptance scenarios**:

1. **Given** a fixture folder and a posted outcome hash, **when** the runner runs, **then** `run.json` holds one row
   per chart in manifest order, and the posted hash is recorded in it.
2. **Given** no outcome hash, or one that is not 64 lower-case hex characters, **when** the runner is started,
   **then** it refuses with `nollm.outcomes_hash` and writes nothing.
3. **Given** a manifest whose chart sha256 does not match the file, **when** the runner runs, **then** it refuses with
   `nollm.fixture_digest` before running anything.

### User Story 3 - No outcomes in engineering code (Priority: P1)

A reviewer confirms that neither the generator nor the runner states what any chart should do. There is no expected
effect, verdict, pass/fail judgement or comparison.

**Independent test**: The manifest and run.json schemas have no field for an expected effect, a verdict or a pass. A
test checks that their key sets have no key from a fixed list of forbidden names.

## Edge Cases

- A chart the reader refuses is still a fixture. Its row records the product's codes at every stage.
- An edit plan for a section or lane with no notes gets the product's extract refusal code as its result.
- Count outside 1..5000 (the scale limit): refused with `nollm.count`.
- An output path inside MidiGenesis-out: refused with `nollm.out_repo` (owner decision 208).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The generator MUST be deterministic in (seed, count, generator version). It reads no clock and no file,
  and it uses no model or network.
- **FR-002**: The directive catalogue MUST name every chart directive type, grouped into four families:
  - header: CHART, SONG, TEMPO, METRE, SWING, SEED, KEY, PART, SOUND, LAYER;
  - pattern: PAT with options, PAT copy, G, M, S, N, A, drum rows, BAR, BARS, CLEAR, DROP, BEND, DIP, SWELL, CC,
    PUMP, PROGRAM;
  - section: SECTION with metre, use with each option, mute, derived use, TEMPO, TEMPO ramp, METRE, SWING, CHORDS;
  - take: TAKE, TAKE preserve, TAKE order, TAKE empty.
  Each chart MUST use every directive that the catalogue lists for its dialect and version. Charts of alternate
  rounds (((k-1) div 6) odd) MUST also use every type the catalogue does not list for their pair. These deliberate
  out-of-place uses are marked as such in the manifest. Charts of the other rounds read cleanly, so edit plans reach
  the writer.
- **FR-003**: The boundary cases MUST include empty TAKE, same-pitch overlaps (in TAKE lines and in grids), order
  clauses, preserve edges (locked crossing notes), and the minimum and maximum of each bounded value (tempo 20 and 400,
  swing 45 and 75, late -50 and 50, PUMP 0 and 127, bars 1 and 64 in patterns and 200 in sections, velocity 1 and 127,
  order count 1 and 128). TAKE ticks stay inside the section: a take that runs past it stops the build of the
  whole chart, which would hide every other directive. The reader's 0..1e8 tick bounds are left to research's
  own fixtures.
- **FR-004**: Each chart MUST carry 0 to 5 seeded edit plans, each of class repitch, add, remove, replace or empty.
  A plan names its section, its lane and its parameters. It MUST NOT state what the edit should do.
- **FR-005**: The manifest (`mg.nollm.fixtures/1`) MUST hold:
  - the generator id and version, and the generator sha256 (over its catalogue and rules text);
  - the seed and the count;
  - one entry per chart: fixture id, chart seed, file, sha256, dialect, version, directives (id, type, line, and an
    out-of-place flag) and edit plans.
  It MUST hold no expected effect.
- **FR-006**: Fixtures MUST be synthetic and non-musical. Titles are "Fixture NNNN". Nothing comes from songs, corpora
  or the private folders.
- **FR-007**: The runner (`mg.nollm.run/1`) MUST:
  - refuse without a posted outcome hash (64 lower-case hex characters);
  - check every chart's sha256 against the manifest before running;
  - record, per chart: the check's findings (code, severity, phase, line), whether expansion produced music, the MIDI
    export sha256 or the product's refusal code, and per edit plan the extract and write result codes and the new
    chart's sha256;
  - write `no product report` wherever the product returned nothing.
  It MUST NOT compare anything with an expectation.
- **FR-008**: Commands: `midigenesis nollm generate --seed S --count N --out DIR` and
  `midigenesis nollm run FIXTURES --outcomes-sha256 H --out DIR`. Refusals exit 5; usage errors exit 2.
- **FR-009**: The output folder MUST be empty or absent. Nothing is ever overwritten or deleted.

### Key Entities

- **Directive type**: a catalogue entry (id such as `pat.bend`, family, dialects and versions where it is in place).
- **Fixture chart**: chart text plus its manifest entry.
- **Edit plan**: class, section, lane and parameters.
- **Run row**: what the product reported for one chart.

## Success Criteria *(mandatory)*

- **SC-001**: Two generations with the same seed and count are byte-identical. A different seed changes at least one
  chart.
- **SC-002**: A 12-chart set covers 100% of the catalogue's directive types and all six dialect and version pairs.
- **SC-003**: Run rows exist for 100% of the charts. Every row holds product codes or `no product report`.
- **SC-004**: The manifest and run.json contain none of the forbidden keys listed in data-model.md, at any depth.

## Assumptions

- The generator's charts are not meant to be musical, and many of them will be refused by the product. That is
  intended: refusals are data for research.
- The posted outcome hash is opaque to the runner. The runner records it and does not read research's file.
- Releasing files into MidiGenesis-tmp/nollm is an operator step, not part of the product.
