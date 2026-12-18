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


### Session 2026-12-18 (lead addition: harness songs)

- Q: How are the 400 harness songs re-proved when their folders hold no song record or post.json?
  → A: Through a new item kind `harness`. It names the folder, the chart source, the delivered MIDI and the prompt, with
  their sha256 values and the arm or sheet id. The source is re-judged in memory with the same post-step computation as
  factory records, under the archived rule set and the current one. Nothing is imported or written into the folder (lead,
  2026-12-18, slot-7 finding).
- Q: How does a plan list 400 folders without 400 hand-written JSON items?
  → A: Through `harness_lists`: tab-separated lists with a header row, one row per folder, whose rows become items. The
  200 V2 re-exports (reexport rows) and the census rows use the same lists.
- Q: Is a missing file or hash a plan refusal or an item quarantine?
  → A: An item quarantine with a named code, so the other songs still run and every census row keeps a disposition:
  - `reprove.harness_missing`: a file, or a listed hash, is absent;
  - `reprove.harness_hash`: a hash differs.
- Q: Does a change between the archived and current rule sets quarantine the song?
  → A: No. It is disclosed as `rule_change`, and the archived rule set alone decides the re-proof. The two rule versions
  stay separate (MG-3676 amendment 001).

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

### User Story 4 - Re-prove a harness song folder (Priority: P1)

An engineer lists the harness song folders in a tab-separated list. Each row names the folder, the delivered MIDI and its
sha256, the prompt sha256 and the arm or sheet id, and optionally the archived state and reasons from the harness status
table. The re-proof checks that the files exist and that their hashes match. It then re-judges the chart source on the
gated build under the archived rule set and the current one, the same way factory records are re-judged.

- A song whose bytes and judgement reproduce is reproved.
- A missing file, a missing or different hash, different MIDI or a different archived judgement quarantines the song with
  its own code.
- The harness folders are never written to.

**Why this priority**: without it the 400 harness songs cannot be re-proved at all (slot-7's finding). The 200 V2
re-exports and the census rows come from the same folders.

**Independent Test**: planted harness folders, each with a prompt, a source chart (the funk-002 dev chart) and a MIDI.

| Case | Expected result |
|------|-----------------|
| Exact (MIDI built from the source with the listed credit) | Reproved |
| The MIDI file is missing | Quarantined, `reprove.harness_missing` |
| The listed prompt hash differs | Quarantined, `reprove.harness_hash` |
| The row gives no prompt hash | Quarantined, `reprove.harness_missing` |
| The MIDI was built with another credit | Quarantined, `reprove.midi_differs` |
| The listed archived state differs | Quarantined, `reprove.decision_differs` |

**Acceptance Scenarios**:

1. **Given** a harness folder whose MIDI and prompt hashes match the list, and whose source re-judged under the archived
   rule set builds the archived MIDI bytes, **When** re-proved, **Then** the item is `reproved`.
   - The result records, for the archived and the current rule set, the rule set, state, reason codes and MIDI sha256.
   - It records the arm or sheet id, and both builds.
2. **Given** a folder where a named file is missing, or a row with no MIDI or prompt hash, **When** re-proved, **Then**
   the item is `quarantined` with `reprove.harness_missing` naming what is missing, and the run goes on.
3. **Given** a listed hash that differs from the file's bytes, **When** re-proved, **Then** the item is quarantined with
   `reprove.harness_hash` naming the file and both hashes. Nothing is re-judged.
4. **Given** archived-rules MIDI that differs from the archived MIDI, **When** re-proved, **Then** the item is
   quarantined with `reprove.midi_differs` and both hashes.
5. **Given** an archived state or reasons in the list that differ from the archived-rules re-judge, **When** re-proved,
   **Then** the item is quarantined with `reprove.decision_differs`, and the differences are listed.
6. **Given** a song whose state or reasons differ between the archived and the current rule set, **When** re-proved,
   **Then** `rule_change` is true, the difference is shown, and this alone does not quarantine the song.
7. **Given** a harness list with reexport rows (folder-relative chart and MIDI, a credit and a MIDI hash), **When**
   re-proved, **Then** each row is re-exported as in User Story 1. A different MIDI hash quarantines it with
   `reprove.harness_hash`.
8. **Given** any harness run, **When** it ends, **Then** every harness folder holds exactly the files it held before,
   byte for byte.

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

- **FR-A14**: A plan item of kind `harness` MUST name these fields:
  - `dialect`;
  - `folder`, relative to the plan;
  - `midi`, relative to the folder;
  - `midi_sha256`;
  - `prompt_sha256`;
  - `arm`, the arm or sheet id.

  It MAY name these fields:
  - `source` (default `source.txt`) and `prompt` (default `prompt.txt`), both relative to the folder;
  - `credit` (default `MG Chart`);
  - `archived {state, reasons}`, where state is ready or held and reasons is a list of reason codes;
  - `number` (default the id);
  - `archived_rules` (default `judge-400`) and `current_rules` (default `judge-strict`);
  - `purpose`, `census` and `historical`.

  A missing `dialect`, `folder`, `midi` or `arm`, or an unknown rule set, refuses the plan with `factory.usage`. A missing
  hash does not refuse the plan: it quarantines the item (FR-A15).
- **FR-A15**: Before anything is re-judged, the harness re-proof MUST check two things:
  - Every named file (source, MIDI and prompt) exists. A missing file quarantines the item with `reprove.harness_missing`
    naming the file. An absent `midi_sha256` or `prompt_sha256` quarantines it with the same code, naming the field.
  - The MIDI and prompt bytes hash to the listed values. A difference quarantines the item with `reprove.harness_hash`,
    naming the file and both hashes.

  In both cases the item is not re-judged, and the run continues with the other items.
- **FR-A16**: The re-proof MUST re-judge the source bytes in memory with the MG-3657 post-step computation (first attempt,
  the item's credit and number), the same computation a factory record's re-proof uses, once under the archived rule set
  and once under the current one. For each it records `{rules, state, reasons, midi_sha256}`. It writes nothing into the
  folder or anywhere else except the report.
- **FR-A17**: The archived-rules MIDI MUST equal the archived MIDI, otherwise the item is quarantined with
  `reprove.midi_differs` and both hashes. A source that builds no MIDI under the archived rules counts as different (the
  re-proved hash is null). When `archived` is given, its state and its sorted set of reason codes MUST equal
  the archived-rules re-judge, otherwise `reprove.decision_differs` with the differences. `rule_change` is true when the
  current-rules state or reasons differ from the archived-rules ones. It is disclosed and never quarantines.
- **FR-A18**: A plan MAY name `harness_lists`, a list of `{file, dialect}`. Each file is a tab-separated list with a header
  row. List files and the folders in them are relative to the plan:
  - Required columns: id, folder, midi, midi_sha256, prompt_sha256 and arm.
  - Optional columns: kind (harness or reexport, default harness), source, prompt, chart, credit, state, reasons
    (comma-joined), census (comma-joined), purpose, maker and scorer.

  Each row becomes one plan item with the same rules as a JSON item. A reexport row resolves `chart` and `midi` inside its
  folder, and checks `midi_sha256` as in FR-A15. An unreadable list, a missing required column or a duplicate id refuses
  the plan with `factory.usage`. Rows count toward the 10000-item limit.
- **FR-A19**: A `reexport` item MAY name `folder`, which makes `chart` and `midi` folder-relative, and `midi_sha256`. When
  that hash is given, it is checked as in FR-A15.
### Key Entities

- **Re-export item**: one credited V2 sheet with its archived V2 MIDI and V1 credit.
- **Re-export table**: the hashes, conductor state, track counts, ordered-event and control comparison of one sheet.
- **Census label**: one of the eight categories of the handoff's action 27.
- **Census row**: one line of census.tsv per result.
- **Record item**: a census row with no re-provable inputs, and the reason why.
- **Harness item**: one harness song folder: the chart source, the delivered MIDI and the prompt with their hashes, the arm or
  sheet id, and the archived judgement.
- **Harness list**: a tab-separated list of harness folders whose rows become plan items.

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

- **SC-A07**: Each planted harness case gets its own code, and an exact planted folder is reproved with both rule sets
  recorded. The cases are: exact, missing MIDI, missing prompt hash, different prompt hash, different credit and different
  archived state.
- **SC-A08**: After a harness run, every planted harness folder is byte-identical to its state before the run. A harness
  list with harness, reexport and labelled rows yields one census.tsv row per result.

## Assumptions

- Music runs the real 200 V2 sheets and the census rows on the gated build later. It writes the plan from its own
  ledger, and Music or the census gate owns that run. Engineering ships only the tool and its synthetic tests.
- The V1 credit text per title comes from Music's V1 credit-source record. Where it is unknown, Music's plan says so,
  and the conductor state "credit only" makes a credit-only difference visible.
- Recomputing scores for titles whose re-export differs is Music's work (R10-6). Research attests event parity
  separately.
- The chart builder used by midi-export is the one the gated build ships. Choosing and freezing the gated build is the
  gate's work.
