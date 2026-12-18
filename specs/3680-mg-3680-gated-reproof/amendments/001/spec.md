# Feature Specification: MG-3680 amendment 001 · V2 re-export and census dispositions in the gated re-proof

**Feature Branch**: `feat/mg-3611-3680a`. The spec folder for this amendment is
`specs/3680-mg-3680-gated-reproof/amendments/001`.

**Created**: 2026-12-18

**Status**: Draft

**Input**: The final handoff's actions 26 and 27, as engineering's check names them (eng-handoff-check.md amendment
A-1; eng-r10-assessment R10-4 and R10-6):

- "Engineering re-exports all 200 V2s and compares conductor, ordered events, credit and controls."
- "MG-3680 covers every step, including invalid, pending, revoked, all 215 copies, 115 broad prototypes, 32
  mismatches, the 12 historical cases and cited examples."

The parent feature is MG-3680 (specs/3680-mg-3680-gated-reproof). Its spec.md, plan.md and tasks.md stay unchanged.
This amendment adds to them and replaces nothing.

## Background

The gated re-proof already re-runs the deterministic work of factory songs and title steps on the gated build. It
re-proves archived reply bytes, checks rebuilt MIDI and binding records, and quarantines any item whose results differ.

The handoff asks for two things the parent spec does not cover:

- **A re-export of each credited V2 sheet.** Each V2 sheet is a chart source revised by hand after V1. The re-export
  runs on the gated build, carries its original V1 credit, and is compared with the V2 MIDI Music archived. The
  comparison names what differs, if anything: the conductor track, the order of events, the credit text, the controls.
  Music then recomputes the scores of any title that differs.
- **A disposition for every census row.** The census includes rows that are invalid, pending or revoked, the 215
  engineering copies, the 115 broad prototype records, the 32 version mismatches, the 12 historical failures and the
  cited examples. The historical maker and scorer of each row must stay readable apart from the replay build.

The re-proof only reports. It never changes a score, a verdict, a song folder or a made/scored record.

## Clarifications

### Session 2026-12-18

Each question below was resolved by a documented default under the CLAUDE.md autonomy rule. These are reversible
lead decisions.

- Q: Which number does the amendment take, given that A-1 in the handoff check says "002"?
  → A: 001. MG-3680 has no amendments folder on proto, so 001 is the next free number (the lead's brief).
- Q: Where do the re-exported MIDI files go?
  → A: Into a `reexport/` folder inside the new report folder, named `<item id>.mid`. The archived V2 MIDI is only read.
  Both versions are kept: the archived one where it was, the re-export beside the report.
- Q: What does "credit" mean for a re-export?
  → A: The credit line written into the conductor track. The plan item names the V1 credit text, and the comparison
  reports whether the conductor tracks differ only in that text ("credit only").
- Q: What counts as "controls"?
  → A: Channel events other than note on and note off: control change, program change, pitch bend, channel pressure and
  key pressure.
- Q: How are census categories given?
  → A: As labels on plan items, from a fixed set: invalid, pending, revoked, copy, broad, mismatch, historical, cited. An
  item may carry several labels. An unknown label refuses the plan.
- Q: How does a census row without usable inputs get a disposition? Examples are an invalid step with no chart, or a row
  whose files were never kept.
  → A: Through a plan item of kind `record` with a required reason. It is always quarantined with
  `reprove.not_reprovable` and that reason, so it is counted and never silently left out.
- Q: For the ordered-event comparison, what is one event, and what is a differing position?
  → A: One event is every event in a track, written out as its absolute tick and its full status and data bytes
  (running status written in full). Meta and system-exclusive events count; the end-of-track marker does not. The
  events of all tracks are merged by tick, then track, then position in the track. A position differs when the two
  events there differ in track, tick or bytes. When one list is longer, each extra position counts as one difference.
- Q: Which exit code and builds does a re-export result report?
  → A: It follows the existing rules: exit 5 when any item is quarantined, 0 when every item is reproved. The result's
  `builds` holds `made` (the item's `made_build`, else `{id: unknown, program_sha256: unknown}`) and `reproved` (the
  running program).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Re-export a credited V2 sheet on the gated build (Priority: P1)

An engineer lists the credited V2 sheets in a re-proof plan, each with its archived V2 MIDI and its V1 credit text, and
runs the re-proof on the gated build. Each sheet is built again into MIDI with that credit.

- If the bytes match, the item is reproved.
- If they differ, the item is quarantined, with a difference table that says where the two files part: the conductor
  track, the order of events, the controls, the track count.
- Either way, the re-exported file is kept beside the report.

**Why this priority**: the handoff names the 200 V2 re-exports as engineering's part of action 26. Music cannot
recompute the affected scores without this table.

**Independent Test**: synthetic charts built by the current build are re-exported. In the cases below, "built" means
built with the same credit unless the case says otherwise.

| Case | Expected result |
|------|-----------------|
| A chart whose archived MIDI was built from it | Reproved |
| The same chart whose archived MIDI was built with another credit | Quarantined, conductor "credit only" |
| A chart whose archived MIDI comes from a chart with one control event added | Quarantined, 1 control difference |
| A chart whose archived MIDI comes from a chart with one note moved | Quarantined, ordered-event differences counted |

**Acceptance Scenarios**:

1. **Given** a re-export item whose chart builds to its archived MIDI bytes with the given credit, **When** re-proved,
   **Then** the item is `reproved`.
   - Its re-export table shows equal hashes, conductor "equal", 0 event differences and 0 control differences.
   - The re-exported file exists in the report folder and equals the archived bytes.
2. **Given** an archived MIDI built from the same chart with another credit text, **When** re-proved, **Then** the item
   is `quarantined` with `reprove.reexport_differs`.
   - The conductor state is "credit only".
   - Ordered-event and control differences are 0.
3. **Given** an archived MIDI that differs from the re-export in one control event, **When** re-proved, **Then** the
   item is quarantined.
   - The table counts the control differences.
   - It names the first one: track, tick, archived bytes and re-exported bytes.
4. **Given** an archived MIDI whose note order or timing differs, **When** re-proved, **Then** the item is quarantined.
   - The table counts the ordered-event differences.
   - It names the first one.
5. **Given** any re-export item, **When** the re-proof runs, **Then** the archived chart and MIDI files are byte-identical
   afterwards. Nothing is written outside the new report folder.

---

### User Story 2 - Every census row gets one disposition (Priority: P1)

An engineer or Music writes one plan item per census row and labels each item with its census categories. Rows that
cannot be re-proved become `record` items with a reason. After the run there is exactly one row per plan item in
`census.tsv`, and the report gives counts per label.

**Why this priority**: action 27 requires that MG-3680 covers every step. A row without a disposition is a gap that
nobody can see.

**Independent Test**: a synthetic plan with one item per label, a `record` item and an unlabelled item. census.tsv has
exactly that many rows, and the per-label counts add up.

**Acceptance Scenarios**:

1. **Given** a plan whose items carry census labels, **When** the re-proof runs, **Then** census.tsv holds one row per
   item, in plan order. Each row gives:
   - the id, kind and labels;
   - the state and codes;
   - the made, scored and reproved build ids;
   - the historical maker and scorer text;
   - the purpose.
2. **Given** a `record` item with a reason, **When** the re-proof runs, **Then** it is `quarantined` with
   `reprove.not_reprovable` and the reason, and it appears in census.tsv.
3. **Given** an item with a label outside the fixed set, or a `record` item without a reason, **When** the plan is read,
   **Then** it is refused with `factory.usage` and nothing is written.
4. **Given** labelled items, **When** the report is written, **Then** `census` in reprove.json lists, for each label
   used, the number of results (one per item, one per attempt for songs), how many were reproved and how many were
   quarantined.

---

### User Story 3 - Historical maker and scorer stay apart from the replay (Priority: P2)

A census row's historical maker and scorer are often inferred or unstamped. They must stay as written, apart from the
builds the replay used, so a replay never rewrites history.

**Independent Test**: an item with historical maker and scorer text keeps them verbatim in its result and in census.tsv,
next to unchanged made, scored and reproved builds.

**Acceptance Scenarios**:

1. **Given** an item with `historical {maker, scorer}`, **When** re-proved, **Then** the result and its census.tsv row
   carry both strings exactly as given.
   - The `builds` field is unchanged.
   - The re-proving build is recorded only as `reproved`.

### Edge Cases

- **A re-export chart fails the chart check, or makes no sound.** The item is quarantined with
  `reprove.reexport_differs`. Nothing is built and no re-export file is written. The table says why.
- **The archived MIDI is not a standard MIDI file, or cannot be parsed.** The byte hashes are still compared. The
  event, control and conductor comparisons read "unparsed", and the item is quarantined when the bytes differ.
- **Two items name the same id.** The plan is already refused (MG-3680 FR-001).
- **An item id contains a character that cannot be used in a file name.** The plan is refused with `factory.usage`
  when the item is a re-export. Re-export ids use letters, digits, `-`, `_` and `.` only.
- **Census labels on song and step items.** They are allowed and reported. The labels never change how an item is
  re-proved.
- **More than 200 event or control differences.** The table gives each count in full, but lists only the first
  difference.
- **Revoked rows.** They are re-proved like any other row. The label records that they were revoked, and the re-proof
  never clears a revocation.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-A01**: A plan item of kind `reexport` MUST name:
  - `dialect`;
  - `chart`, the credited V2 sheet;
  - `midi`, the archived V2 MIDI;
  - `credit`, the V1 credit text, required and not empty.

  It MAY name `purpose`, `made_build {id, program_sha256}`, `historical` and `census`. Missing required fields refuse
  the plan with `factory.usage` before anything is written.
- **FR-A02**: The re-export MUST build the chart into MIDI on the running build, the same way midi-export does, with the
  item's credit, in memory.
- **FR-A03**: The re-export MUST be compared with the archived MIDI, and the result MUST record each of these:
  - **Hashes**: the archived and re-exported sha256.
  - **Conductor**: `equal`, `credit only` (equal once the conductor's text events are left out), `differs` or
    `unparsed`.
  - **Tracks**: the track count of each file.
  - **Ordered events**: the merged event order across all tracks, by tick, then track, then position in the track. One
    event is its absolute tick plus its full status and data bytes (running status written in full); meta and
    system-exclusive events count, the end-of-track marker does not. A position differs when the track, tick or bytes
    differ, and each extra position of the longer list counts as one difference. The result records the number of
    differing positions and the first difference (track, tick, archived bytes, re-exported bytes).
  - **Controls**: the same comparison restricted to control change, program change, pitch bend, channel pressure and
    key pressure.
- **FR-A04**: Any difference in the bytes MUST quarantine the item with `reprove.reexport_differs`. Equal bytes and an
  empty difference table give `reproved`. Exit codes follow MG-3680 FR-011. The result's `builds` holds `made` (the
  item's `made_build`, else `unknown`) and `reproved` (the running program). A chart or archived MIDI that is missing or
  unreadable quarantines the item with `reprove.input_mismatch` naming the file; nothing is built and the run goes on.
  The purpose of a `reexport` or `record` item is its `purpose`, else `unstated`, and it is never changed.
- **FR-A05**: The re-exported bytes MUST be written to `reexport/<id>.mid` inside the new report folder, before the
  report is placed. Archived files are only read. Nothing is written into any song folder or any made/scored record.
  A failure to write a re-export file or census.tsv stops the run with `factory.io` (exit 3), and reprove.json is not
  placed, so a report never exists without its companion files.
- **FR-A06**: Every plan item MAY carry `census`, a list of labels from the fixed set: invalid, pending, revoked, copy,
  broad, mismatch, historical, cited. An unknown label, a repeated label or a list that is not a list of strings
  refuses the plan with `factory.usage`.
- **FR-A07**: Every plan item MAY carry `historical {maker, scorer}`, with strings or nulls. Both are copied verbatim
  into the result and never compared or changed.
- **FR-A08**: A plan item of kind `record` MUST name a non-empty `reason`. It is quarantined with
  `reprove.not_reprovable` carrying that reason, and no file is read for it.
- **FR-A09**: The report MUST add `census`, which maps each label used to `{items, reproved, quarantined}`, counted in
  results (one per item, and one per attempt for songs). The totals
  MUST add `reexports`, `reexports_differ` and `records`. Every existing field, item kind and code keeps its meaning.
- **FR-A10**: The run MUST write `census.tsv` beside reprove.json, with a header and one row per result. A song item
  gives one row per re-proved attempt, as it gives one result per attempt. The columns are:

  ```
  item  kind  labels  state  codes  made  scored  reproved  historical_maker  historical_scorer  purpose
  ```

  Rows follow plan order. Labels and codes are joined by commas. Empty values read `-`. Tabs and line breaks inside
  values are replaced by spaces. census.tsv is placed with the same temporary-name-then-rename rule as the report.
- **FR-A11**: The re-proof MUST make no model call, open no network connection and start no other program. The new
  logic lives in the Qt-free core.
- **FR-A12**: Tests MUST use only synthetic charts and MIDI built in the test. No Music chart and no file under
  MidiGenesis-tmp or MidiGenesis-out is used.
- **FR-A12a**: The same plan on the same build MUST give byte-identical reprove.json, census.tsv and re-export files.
- **FR-A13**: The re-proof MUST change no scoring rule, acceptance rule, verdict or census number of Music's lane. It
  only reports dispositions.

### Key Entities

- **Re-export item**: one credited V2 sheet with its archived V2 MIDI and V1 credit.
- **Re-export table**: the hashes, conductor state, track counts, ordered-event and control comparison of one sheet.
- **Census label**: one of the eight categories of the handoff's action 27.
- **Census row**: one line of census.tsv per result.
- **Record item**: a census row with no re-provable inputs, and the reason why.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-A01**: A synthetic V2 sheet rebuilt with its own credit is reproved with 0 differences, and its re-export file
  equals the archived bytes.
- **SC-A02**: Each planted re-export case gets its own table reading and is quarantined. The cases are: a credit-only
  change, one control event, one moved note, and a chart that fails the check.
- **SC-A03**: census.tsv has exactly one row per result: one per item, and one per attempt for songs. That holds for a
  plan with every label, a record item and an unlabelled item. Per label, reproved plus quarantined equals the items.
- **SC-A04**: 100% of results keep their historical maker and scorer text verbatim.
- **SC-A05**: After a run, every archived input file is byte-identical, and nothing exists outside the new report folder
  that did not exist before.
- **SC-A06**: Every existing MG-3680 core and CLI test passes unchanged.

## Assumptions

- Music runs the real 200 V2 sheets and the census rows on the gated build later. It writes the plan from its own
  ledger, and Music or the census gate owns that run. Engineering ships only the tool and its synthetic tests.
- The V1 credit text per title comes from Music's V1 credit-source record. Where it is unknown, Music's plan says so,
  and the conductor state "credit only" makes a credit-only difference visible.
- Recomputing scores for titles whose re-export differs is Music's work (R10-6). Research attests event parity
  separately.
- The chart builder used by midi-export is the one the gated build ships. Choosing and freezing the gated build is the
  gate's work.
