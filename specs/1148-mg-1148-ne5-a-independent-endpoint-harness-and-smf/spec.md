# Feature Specification: NE5' a, independent endpoint harness and SMF multiset

**Feature Branch**: `round8/specs` (spec folder `specs/1148-mg-1148-ne5-a-independent-endpoint-harness-and-smf`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1148 (allocated in 155f0642d from the engineering allocation draft, steer.md 844e3741f §6 "NE5'", slices
E1 and E2; research table row B3; priority P1; batch S2). Scope as drafted: "E1 harness + endpoint hash; E2 SMF note
multiset through the independent parser (tests/oracles). Never links mg_core product code." Acceptance as drafted:
`ne5.independent_multiset` plus a configure-time link check: the endpoint target has no mg_core dependency; planted
missing-window and empty-track songs fail; the multiset equals hand fixtures. Predecessors: MG-1037 (SMF oracle contract
byte fixtures and error offsets), MG-1038 (product/oracle overlap compare), MG-1045 (independent paired checks), MG-1145
(G1 census), MG-1144 (D1 shared validator). Research inputs (research/paper, input files, not ledger edges):
`docs/lab/research-review-audit/agents-1210b/q9-q11/q10-rule-v2.md` §4 (the canonical event tuple and multiset rule) and
`q10-cases-v2.md` (planted cases); F0 receipt row 10 in `docs/lab/research-review-audit/rp-200/f0-receipt-review.md`
("checker links no mg_core product code"). MG-1149 (NE5' b: lineage, wire receipts, instrument-error classes, frozen
version) builds on this harness.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: When does a declared window count as "missing" in the exported SMF? → A: When no exported note has its on tick
  inside the window's half-open tick range [start, end), computed from the window list in the run records and the SMF
  division; a window list that is absent or unreadable fails the song as "missing record" (fail-closed).
- Q: Which tracks can make a song fail as "empty track"? → A: Only tracks named in the song's role map; a track with no
  note events that is not in the role map (for example a tempo or meta-only track) is ignored and listed in the report.
- Q: What form does the multiset report take? → A: Two files per song: a tab-separated multiset file (one line per
  distinct canonical event followed by its count, header line with the endpoint hash) and a small JSON report with the
  endpoint hash, input sha256 values, failures and a pass/fail verdict; neither file is ever overwritten.
- Lead decision 2026-12-10 (reversible): `governance.oracle_independence` going from 7/7 to 8/8 planted cases (the
  added planted NE5' endpoint variant, FR-002, SC-001) is accepted by the lead.
- Lead decision 2026-12-10 (reversible): exit codes follow the MG-1023 table: 0 verdict pass; 5 verdict fail (reports
  written); 7 refusal with nothing written (an existing report file, a path with a `MidiGenesis-out` or `r6-holdout`
  component, a bad `song_id`); 2 usage (unknown or missing argument); 3 io (unreadable song file, binary or source
  manifest); 1 only for an internal error. This replaces the earlier exit 1 for a fail and exit 2 for every refusal.
- Lead decision 2026-12-10 (reversible): quiet windows and protected roots follow the one machine-wide convention
  (MG-1145, MG-1152): the marker file `.claude/worktrees/build-tokens/quiet-window` in the main checkout, with
  protected roots listed in it or in the sibling `protected-roots.txt`. NE5' runs here only through its CTest tests on
  repository fixtures, which do not start while that marker exists; the endpoint keeps its named-component path
  refusal and reads no marker itself.

## User Scenarios & Testing *(mandatory)*

The users are the research lead, who decides Q10 for each initiated song from raw records with a checker that shares no
code with the product, and the oracle-independence reviewer, who must be able to see that the checker cannot inherit a
product bug.

### User Story 1 - An independent endpoint that cannot link product code (Priority: P1)

NE5' is a separate endpoint program, built from the independent oracle sources only. A configure-time check refuses
the build if the endpoint target depends on mg_core or includes a product header, and every NE5' report names the
endpoint's identity hash so a reader knows exactly which checker produced it.

**Why this priority**: E1; steer §6 "an independent endpoint that never links mg_core product code"; without it, a
product defect could hide in both the product and its checker (F0 receipt row 10).

**Independent Test**: the configure-time link check passes on the real endpoint and fails on a planted variant that
links mg_core or includes a product header, naming the offending dependency.

**Acceptance Scenarios**:

1. **Given** the endpoint target as built, **When** the configure-time link check runs, **Then** it reports no mg_core
   dependency and no product include path, and configuration continues.
2. **Given** a planted endpoint variant that links mg_core (or includes a product header), **Then** the check fails and
   names the dependency or header.
3. **Given** any NE5' report, **Then** it carries the endpoint identity hash (sha256 of the endpoint binary and of its
   sorted source list), and two reports from the same build carry the same hash.

---

### User Story 2 - The final SMF becomes a canonical note multiset through the independent parser (Priority: P1)

NE5' reads a song's exported Standard MIDI File with the independent oracle parser and writes its notes as a multiset of
canonical events (role, channel, track, on tick, off tick, pitch, velocity) with multiplicity, in a stable order, so
MG-1149 and research can compare it with the rebuild from raw records.

**Why this priority**: E2; q10-rule-v2 §4 step 3 compares canonical events with multiplicity; the multiset is the base
of every Q10 verdict.

**Independent Test**: `ne5.independent_multiset`: on hand-typed fixture files, the multiset output equals the
hand-written expected multiset byte for byte after the header line (whose endpoint hash is checked against `--identity`); planted missing-window and empty-track songs fail with a named reason.

**Acceptance Scenarios**:

1. **Given** a hand fixture SMF with known notes (including two identical notes and a note-on with velocity 0 used as
   note-off), **When** NE5' builds the multiset, **Then** the output after the header line equals the hand-written expected file, with
   multiplicity 2 for the identical pair.
2. **Given** a song whose window list (from its run records) declares 16 windows but whose SMF has no note inside one
   declared window, **Then** NE5' reports "missing window" naming the window, and the song fails.
3. **Given** a song whose role map names a track that has no notes in the SMF, **Then** NE5' reports "empty track" naming
   the track and role, and the song fails.
4. **Given** a malformed SMF (one of the existing corrupt planted files), **Then** NE5' reports the oracle refusal with
   its byte offset and the song fails; no partial multiset is written as valid.

### Edge Cases

- An unclosed note (note-on without note-off) or an unmatched note-off: reported through the oracle's reporting pairing
  mode (MG-1037) as a failure; never silently closed at the song end.
- An SMPTE time division: refused (Q3 already fails such a file).
- Two notes identical in every canonical field: kept with multiplicity 2, never merged.
- A track name missing from the role map: the note's role is `unmapped`, and the song fails (no guessed role).
- A quiet window is active: NE5' runs do not start; the frozen bin-root, the freeze worktree and the reserve-build
  binaries are never read as inputs or written.
- Q sealing (design v6.9 §11): this feature produces the harness and runs on fixtures only; it is never run on study
  core or extension cells before their last end record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: NE5' MUST be its own endpoint program (`mg_oracle_ne5`) built only from independent oracle sources under
  tests/oracles: its own sources plus the MG-1037 independent SMF reader, reporting pairing and sha256 sources
  (tests/oracles/fileformat) and the oracle family's own JSON reader (tests/oracles/metric_family). It MUST NOT link
  mg_core, any other product library (`mg_*` other than `mg_oracle_*`) or Qt, directly or transitively, MUST NOT have a
  product include directory (`include/`, `src/`) and MUST NOT include a product header.
- **FR-002**: A configure-time link check MUST stop configuration, naming the dependency, when the endpoint target's
  link closure reaches mg_core, another product library or Qt, or its include directories name a product include
  path. Because a violating target cannot sit in the normal build, the CTest `ne5.link_check` MUST configure separate
  planted projects (one linking a stand-in mg_core, one naming the product include folder) and expect each to fail
  naming the item, plus a clean project that configures. The endpoint MUST also be listed in the oracle list so
  `governance.oracle_independence` covers it (that test MUST require `target=mg_oracle_ne5` in the real list), and a
  planted never-built endpoint variant that links mg_core and includes a product header MUST be detected by that test.
- **FR-003**: Every NE5' report MUST record the endpoint identity: the sha256 of the endpoint binary, the sha256 of its
  source manifest (one line per source, its sha256 and its path relative to the source root, sorted by path) and the
  endpoint hash combining both as defined in contracts/ne5-reports.md and data-model.md. A missing binary or manifest
  MUST be a refusal, never an empty hash.
- **FR-004**: NE5' MUST parse the exported SMF with the independent oracle parser, pair notes with the MG-1037
  reporting pairing (a note-on with velocity 0 is a note-off; first in, first out per channel and key within a track),
  and build the multiset of canonical events (role, channel, track, on tick, off tick, pitch, velocity) with
  multiplicity. Ticks are raw source ticks at the SMF header division (no rescale to 480 PPQ and no quantisation,
  unlike the MG-1037 tuple layer, whose tuples omit the channel); track is the track's first track-name text; role is
  the role map's value for that name.
- **FR-005**: The multiset output MUST be deterministic: a tab-separated file whose first line carries the endpoint hash
  and the input sha256 values, then a column line, then one line per distinct canonical event followed by its count,
  sorted in tuple field order (role and track by byte-wise string order, the other fields numerically). A JSON report
  beside it MUST record, in a fixed key order, the endpoint identity, the sha256 of every input, the event counts, the
  ignored tracks, the failures (sorted) and the verdict. Neither file may hold a time stamp, host name or absolute path,
  so byte-equal inputs on the same build give byte-equal files.
- **FR-006**: NE5' MUST fail a song with a named code (data-model.md): `missing_window` when no exported note has its on
  tick inside a declared window's tick range [start, end); `missing_record` when the window list or role map is absent
  or unreadable; `division_mismatch` when the song input's division differs from the SMF header; `empty_track` when a
  track named in the role map has no note events (tracks outside the role map without notes are ignored and listed);
  `unclosed_note` or `unmatched_off` for unpaired notes (never closed silently at the song end); `unmapped_role` when a
  track with notes is not in the role map; `track_id_ambiguous` when two note tracks share a name or a note track has
  none; and `smf_refused` (reason, byte offset, track, status) when the oracle refuses the file, including an SMPTE
  division. On `smf_refused` no multiset file is written, only the JSON report with verdict `fail`. A song passes only
  with zero failures.
- **FR-007**: `ne5.independent_multiset` MUST compare, for each hand-typed fixture, the multiset file after its first
  line byte for byte with a hand-written expected file, check that the first line's endpoint hash equals the
  endpoint's `--identity` output, and compare the verdict and failure codes with a hand-written expected verdict. It
  MUST include the planted missing-window, empty-track and corrupt-file cases and the other failure codes of FR-006,
  and run each passing fixture twice to compare whole reports (SC-004).
- **FR-008**: NE5' MUST read only its named inputs (the song input file, the SMF it names, its own binary and source
  manifest) and MUST make no network connection, no provider call and no write outside its output folder. It MUST
  stop with nothing written and one stderr line when either report file already exists (exit 7), when an argument
  is missing or unknown (exit 2), or when its identity cannot be read (exit 3) (contracts/ne5-cli.md, MG-1023 table).
- **FR-009**: In this feature NE5' MUST run only through its CTest tests on repository fixtures; it MUST NOT be run on
  study core or extension cells (design v6.9 §11), and its tests follow the lane rule that CTest runs and gates do not
  start while the machine-wide quiet-window marker `.claude/worktrees/build-tokens/quiet-window` exists in the main
  checkout. The endpoint MUST refuse (exit 7, nothing written) any input or output path with a
  `MidiGenesis-out` or `r6-holdout` component, and the tests MUST pass it no path under the frozen bin-root, the freeze
  worktree or the reserve-build binaries.
- **FR-010**: NE5' MUST take the window list, role map and division from a song input file in the form of
  contracts/ne5-reports.md (`ne5-song-v1`); filling that file from the MG-1133/MG-1134 run records is outside this
  feature (MG-1149).

### Key Entities

- **NE5' endpoint**: the independent checker program and its identity hash.
- **Canonical event**: (role, channel, track, on tick, off tick, pitch, velocity).
- **Multiset report**: the sorted canonical events with multiplicity, the failures found and the endpoint hash.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The configure-time check passes on the real endpoint; `ne5.link_check` sees both planted projects (mg_core
  link, product include folder) fail naming the item and the clean project configure (2 of 2 detected); and
  `governance.oracle_independence` detects the planted endpoint variant (8 of 8 planted cases).
- **SC-002**: The multiset file of every hand fixture equals its expected file byte for byte after the first line, and
  the first line's endpoint hash equals `--identity`.
- **SC-003**: The planted missing-window, empty-track and corrupt-file songs fail with `missing_window`, `empty_track`
  and `smf_refused` respectively (3 of 3), and each other planted case gives its expected code.
- **SC-004**: Two runs on the same inputs and build give byte-equal reports, including the endpoint hash.
- **SC-005**: `oracle.smf_contract`, `governance.r6_oracle_smf_parity` and `oracle.lock_contract` pass unchanged.

## Assumptions

- The independent SMF parser, its error offsets and its reporting pairing mode come from MG-1037; the overlap rules
  (velocity 0, channel) agree with MG-1038; the independence pattern follows MG-1045.
- The declared window list and role map are read from the run records of MG-1133/MG-1134 (and the GEN census of
  MG-1145); this feature reads them as data and does not define them.
- The rebuild from raw records, the lineage check, wire receipts, instrument-error classes and the frozen version hash
  are MG-1149; this feature delivers only the harness, endpoint hash and SMF multiset.
- MG-1144 (D1) and MG-1145 (G1) stay predecessor edges from the allocation because their record formats feed the later
  study-run inputs; this slice consumes none of their code and reads only its own song input form (FR-010).
- The q10-rule-v2 and q10-cases-v2 files are research input files, not ledger edges; this feature uses their tuple
  definition and does not edit them.
