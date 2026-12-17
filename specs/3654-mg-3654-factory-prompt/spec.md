# Feature Specification: Song factory prompt sheet and assembly, format pinned per arm (MG-3654)

**Feature Branch**: `feat/mg-3653-factory-core`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 195 (2026-12-17): "make create fully implement the song factory", factory item 2, and owner decision 200 (parity with the harness). It extends MG-3589 Create and uses the MG-3653 factory brief.

## Background

The harness that made the 400 songs of 2026-12-13 to 12-16 filled a prompt template for each song. The template had three slots: the brief, the chart format guide and an example chart. The harness also wrote several pieces of text from tables:

- the spelled scale notes;
- the numbered lane list of the dialect;
- a metre counting rule;
- for industrial songs, a tuning line.

A template change meant a new set of files on disk, not a run-time text replace. The product now builds the same kind of request itself. A **prompt sheet** pins:
- the system text;
- the template;
- the format guide;
- the example chart;
- the dialect and chart version it targets.

Qt-free code then assembles the request for one brief, and hashes every part and the whole, so a run can state exactly what each song was asked. MG-3589 Create stays unchanged for people who do not use the factory.

## Clarifications

### Session 2026-12-17

These are reversible lead decisions, taken during an autonomous run.

- Q: Which bytes are hashed, and what line endings do they use? → A: UTF-8 text with no byte-order mark and LF line endings. A sheet file's CR LF pairs are refused with `factory.sheet_schema`, never rewritten. Each generated part ends with one LF.
- Q: Does `--brief` take only a single brief? → A: `--brief` takes either a brief file (`mg.factory.brief/1`) or a pool file (`mg.factory.pool/1`) with `--number N`. A pool without `--number` is a usage error (exit 2). A brief read from a file is checked with the MG-3653 rules first; a failing brief is refused with `factory.brief_range`.
- Q: How is a slot filled? → A: The slot token is replaced by the part's text exactly, and the template's own text around it is never changed.
- Q: How is the sheet's own hash computed? → A: It is the sha256 of the sheet's canonical JSON, with sorted keys and no `sha256` field. A sheet file may carry `sha256`; when it does not match, the sheet is refused with `factory.sheet_schema`.
- Q: What does the metre rule use for the bar length of a compound metre? → A: Steps per bar = numerator × 16 / denominator, the same rule as the MG-3653 riff grid. Compound metres (6/8, 9/8, 12/8) count dotted-quarter beats of 6 steps. The rule states the written chart tempo as the felt bpm × 1.5, rounded to the nearest whole number.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Assemble one song's request from a brief and a pinned sheet (Priority: P1)

A person, or the batch runner (MG-3656), picks a sheet such as `funk-chart3@1` and a factory brief. They get the exact system text and user text to send, plus a manifest that names the sheet and the hash of every part.

**Why this priority**: Without it no factory song can be sent with a known, recorded treatment (AC-1).

**Independent Test**: Assemble the same brief with the same sheet twice; the bytes and hashes are identical. Assemble it with each built-in sheet; each matches its golden hash.

**Acceptance Scenarios**:

1. **Given** the built-in sheet `funk-chart3@1` and a funk brief, **When** the request is assembled, **Then**:
   - the user text contains the rendered brief, the CHART 3 format guide, the example chart, the numbered lane list, the spelled scale notes and the metre rule;
   - the manifest lists the sha256 of each sheet part, of each generated part, of the system text and of the user text.
2. **Given** the same brief and sheet, **When** assembly runs again on any machine, **Then** every byte and hash is identical.
3. **Given** the same brief with `funk-legacy@1` instead, **When** it is assembled, **Then** only the sheet-part hashes and the assembled hashes change; the generated-part hashes stay the same.
4. **Given** an industrial brief and `industrial-chart2@1`, **When** it is assembled, **Then** the user text also carries the tuning line.

---

### User Story 2 - Refuse a bad sheet or a mismatched brief before any send (Priority: P1)

A sheet the product cannot use is refused when the request is planned, before anything leaves the machine. This covers an unknown dialect or chart version, a template with no brief slot or with an unknown slot, a system text over the command-line limit, and a brief from another profile.

**Why this priority**: AC-2. A refused sheet must never cost a call or be truncated silently.

**Independent Test**: One planted sheet per refusal code; each is refused with its code and nothing is written.

**Acceptance Scenarios**:

1. **Given** a sheet whose dialect is `jazz` or whose chart version is 4, **When** it is loaded, **Then** it is refused with `factory.sheet_dialect`.
2. **Given** a template without `<<BRIEF>>`, or with a slot `<<MOOD>>`, **When** it is loaded, **Then** it is refused with `factory.sheet_slot`.
3. **Given** a system text of 24,001 bytes, **When** it is loaded, **Then** it is refused with `factory.sheet_too_long`, and nothing is truncated.
4. **Given** an industrial brief and a funk sheet, **When** they are assembled, **Then** the request is refused with `factory.sheet_profile`.

---

### User Story 3 - List sheets and write a request to disk from the command line (Priority: P2)

A person lists the built-in sheets with their part hashes. They then write one song's request to a folder for review or for an external sender.

**Why this priority**: It makes the sheet visible and testable without the GUI. The batch runner uses the same core.

**Independent Test**: `factory sheets` lists six sheets. `factory prompt --out-dir` writes three files, prints the manifest and refuses an existing folder.

**Acceptance Scenarios**:

1. **Given** no options, **When** `midigenesis factory sheets` runs, **Then** it prints the six built-in sheets with id, version, dialect, chart version and part hashes.
2. **Given** a brief file and `--sheet funk-chart2@1 --out-dir D`, **When** `factory prompt` runs, **Then**:
   - D holds system.txt, user.txt and prompt.json;
   - the sha256 of each file equals the one in the manifest.
3. **Given** D already exists and is not empty, **When** it runs again, **Then** it is refused with `factory.exists`, exit 5, and nothing is changed.
4. **Given** `--sheet my-sheet.json`, a sheet file supplied by the person, **When** `factory prompt` runs, **Then**:
   - the file is read and never changed;
   - the same checks apply;
   - the manifest records the hash of the file's sheet.

### Edge Cases

- A template that uses a slot twice: each use is filled with the same text.
- A sheet whose example chart is empty: `<<EXAMPLE>>` fills with nothing. The sheet stays valid, and the example hash is the hash of the empty text.
- An assembled user text that is empty, or over 400,000 bytes (the route limit): refused with `factory.sheet_too_long`.
- An imported brief (MG-3653 FR-014: hook and form as text). The brief block prints that text in place of the structured hook and form.
- A metre outside the built-in grouping table, such as 11/8: the metre rule states steps per bar and beat starts at every eighth, with no named grouping.
- Additive metres `a/b+c/d` in an imported brief: the rule lists each part with its steps, and the bar length is their sum.
- A sheet file over 16 MiB, or one that is not JSON: I/O error (exit 3) or parse error (exit 4).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A prompt sheet `mg.factory.sheet/1` holds the following:
  - `id` (1-64 characters from a-z, 0-9 and `-`) and `version` (a whole number from 1), written `id@version`;
  - `dialect` (`funk` or `industrial`);
  - `chart_version` (1 = legacy, with no CHART line; 2 = CHART 2; 3 = CHART 3);
  - `system` text and `template` text;
  - `format` guide text and `example` chart text;
  - `placement`: where the system text goes, either `system` (sent as the system prompt) or `user` (placed at the head of the user text). The default is `system`.
- **FR-002**: Six built-in sheets ship with the product, written for it:
  - `funk-legacy@1`, `funk-chart2@1` and `funk-chart3@1`;
  - `industrial-legacy@1`, `industrial-chart2@1` and `industrial-chart3@1`.

  No text from the harness, the PM or the 400 songs is copied into them. A changed built-in text is a new version, never an edit of a shipped one; a golden test pins every built-in hash.
- **FR-003**: The template's slots are `<<BRIEF>>`, `<<FORMAT>>`, `<<EXAMPLE>>`, `<<LANES>>`, `<<SCALE>>`, `<<METRE>>` and `<<TUNING>>`.
  - `<<BRIEF>>` is required.
  - Any other `<<NAME>>` is refused with `factory.sheet_slot`.
  - Text between slots is kept byte for byte.
- **FR-004**: The generated parts are made by product code from the brief and the sheet's dialect, never typed by hand:
  - **lanes**: the dialect's lanes in track order, one per line as `NN CODE name`;
  - **scale**: the tonic, the mode and the spelled scale notes, using the same speller as MG-3653;
  - **metre**: steps per bar (sixteenths), the beat starts, the grouping for 5/4 (3+2), 7/8 (2+2+3), 6/8 and 12/8 (dotted beats, with the felt tempo × 1.5 written as the chart tempo), additive metres listed part by part, and a one-bar example count line;
  - **tuning**: for industrial briefs only, the lowest guitar string, which is the brief's tonic at the highest octave at or below E2. For funk it is the line "standard tuning (lowest string E2)";
  - **brief**: every brief field on its own labelled line (title, tempo, metre, swing, scale, family, front lanes, pocket, hook, form, surprise, ending), headed by a line stating that every field is binding.
- **FR-005**: Assembly produces the following:
  - **system text**: the sheet's system text;
  - **user text**: the template with every slot filled. With `placement: user`, the system text plus one blank line comes first, and the system text sent is empty.

  The same brief and sheet always give identical bytes.
- **FR-006**: The manifest `mg.factory.prompt/1` records:
  - the sheet id, version, dialect, chart version and placement;
  - the sheet sha256 (canonical JSON of the sheet);
  - the sha256 of each sheet part (system, template, format, example);
  - the sha256 of each generated part (brief, lanes, scale, metre, tuning);
  - the brief's own sha256;
  - the sha256 and byte size of the system text sent and of the user text;
  - its own sha256 over all of the above.
- **FR-007**: The following are refused before any send, and nothing is written:
  - an unknown dialect or chart version: `factory.sheet_dialect`;
  - a missing `<<BRIEF>>` or an unknown slot: `factory.sheet_slot`;
  - a brief profile that does not match the sheet dialect (`funk@*` with `funk`, `industrial_metal@*` with `industrial`): `factory.sheet_profile`;
  - a system text over 24,000 bytes, or an assembled user text that is empty or over 400,000 bytes: `factory.sheet_too_long`;
  - a sheet file missing a field, or with a wrong field type or schema: `factory.sheet_schema`.
- **FR-008**: `midigenesis factory sheets` lists the built-in sheets: id@version, dialect, chart version, placement and the sheet sha256, one per line.
- **FR-009**: `midigenesis factory prompt --sheet ID@VER|FILE.json --brief BRIEF.json|POOL.json [--number N] [--out-dir DIR]` assembles the request and prints the manifest JSON.
  - A `--sheet` value ending in `.json` is read as a sheet file. Any other value is looked up among the built-in sheets; an unknown id@version is refused with `factory.sheet_schema`, exit 5.
  - With `--out-dir`, it writes system.txt, user.txt and prompt.json into a new or empty folder.
  - A non-empty folder is refused with `factory.exists`, exit 5.
  - Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation. Input files are at most 16 MiB and are read only.
- **FR-010**: MG-3589 Create is not changed. A request made with no brief and no sheet keeps its bytes. A test pins the Create text hash for a fixed sentence.
- **FR-011**: The feature makes no model call and no network connection, and needs no Qt in the core part.

### Key Entities

- **Prompt sheet**: a named, versioned bundle (FR-001). It is built in, or a file supplied by the person.
- **Generated part**: text derived from the brief and the dialect (FR-004).
- **Assembled request**: the system text and user text for one brief and one sheet.
- **Prompt manifest**: the hashes and sizes of every part (FR-006). The batch runner and the song record (MG-3659) copy it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a fixed brief, each of the six built-in sheets gives its golden user-text and system-text hashes on every run and platform.
- **SC-002**: Assembling the same brief and sheet 100 times gives one distinct manifest hash.
- **SC-003**: Each refusal code has a planted sheet or brief that is refused with that code, and no file is written.
- **SC-004**: Switching the sheet for a fixed brief changes 0 generated-part hashes, as long as the dialect stays the same.
- **SC-005**: The MG-3589 Create text for a fixed sentence keeps its pinned hash.

## Assumptions

- Owner Q4 is open: whether harness or PM sheets may ship. Until it is answered, the product ships only its own texts, and a person may supply any sheet as a file.
- The format guides in the built-in sheets are short product texts written from the product's chart reader rules (MG-3594, MG-3599, MG-3620), not the harness guides.
- The batch runner (MG-3656) and the API route (MG-3655) send the assembled text. This feature only assembles and records it.
- Twists (MG-3667) extend the sheet with named variants. They are out of scope here.
