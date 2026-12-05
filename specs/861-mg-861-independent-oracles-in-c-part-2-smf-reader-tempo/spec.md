# Feature Specification: Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle

**Feature Branch**: `feat/mg-861-oracles-part2`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-861 (R6-286). Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. Behaviour: the file-format oracles stay independent and are C++. Acceptance: each oracle gives identical results on every case of its tests, independence passes; tests named here pass. Failure that must be detectable: a result differs or independence fails."

## Context

Five file-format oracles check what the product writes to disk with code that shares nothing with the product:

- the **independent Standard MIDI File (SMF) reader and production-export oracle**, which re-reads every exported
  MIDI file and re-derives the stems metadata, keyswitches, articulation controllers, automation lanes and the
  same-key overlap rule of the production MIDI export;
- the **tempo map oracle**, which recomputes exact tempo-map times, bar.beat.tick positions and inverse lookups of
  the tempo reference fixture with exact fractions;
- the **visual adapter**, the reference consumer of the visual interchange and the audiovisual export (schema
  refusal, times, energy, frame plan, WAV and MIDI alignment);
- the **visual feed oracle**, which re-derives every frame range and cue of the visual feed with zero tolerance;
- the **bundle oracle**, which checks exported production bundles (hashes, MIDI format, tempo, track
  synchronisation, note lifecycle, WAV duration).

Today they are Python scripts, and two Python harnesses under `tests/scripts/` drive the SMF reader (a self-test on
hand-built bytes and a negative control on tampered exports). Part 1 (MG-843) moved the metric-family oracle to C++
and introduced the oracle independence rule and its governance check. This feature moves these five oracles and the
two harnesses to C++ and CMake under the same rule, keeping every CTest name and verdict.

## Clarifications

### Session 2026-12-04

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The file-format oracles run as C++ and give the same verdicts (Priority: P1)

An agent or the lead runs the Release suite after a change to MIDI export, tempo handling, the visual exports or the
production bundle. The eleven existing oracle checks (`oracle.production_midi`, `oracle.production_midi_fixture`,
`oracle.production_midi_negative`, `oracle.smf_reader_selftest`, `oracle.tempo_map`, `oracle.visual_fixture`,
`oracle.visual_av`, `oracle.visual_av_delayed`, `oracle.visual_feed_alignment`, `oracle.export_bundle`,
`oracle.cli_bundle`) run the C++ oracles, need no Python, and report every disagreement exactly as before.

**Why this priority**: these oracles are the independent guard on everything the product writes to disk; they must
keep their strength through the language change.

**Independent Test**: `ctest --preset windows-msvc-release -R "^oracle\.(production_midi|smf_reader_selftest|tempo_map|visual_|export_bundle|cli_bundle)"`.

**Acceptance Scenarios**:

1. **Given** the current tree and the product's reference exports, **When** each of the eleven oracle checks runs,
   **Then** it passes with the same summary line (same counts) the Python oracle printed on the same tree, as
   recorded in the parity evidence.
2. **Given** the C++ and the Python oracle run side by side on the same inputs before the Python files are deleted,
   **When** both finish, **Then** both give the same exit code and the same summary or defect lines on every case
   (clean reference outputs and every planted negative case), and both verdicts are recorded in the parity evidence.
3. **Given** a tampered copy of a production export (a stem note count, keyswitch count, last tick or the end tick
   raised by one, a flipped byte in a stem file, or a stem replaced by the song file), **When** the production
   oracle checks it, **Then** each tampered copy is reported as a mismatch or failure and
   `oracle.production_midi_negative` passes only when all six are reported.
4. **Given** the hand-built SMF byte cases of the reader self-test (running status, note-on velocity 0 as note-off,
   meta and SysEx lengths, multi-byte delta times, lane interpolation, keyswitch expectation) and nine corrupt files
   (bad magic, truncated chunk, five-byte length, missing data byte, running status without a status, no End Of
   Track, data after End Of Track, wrong track count, SMPTE division), **When** `oracle.smf_reader_selftest` runs,
   **Then** every valid case reads as expected, all nine corrupt files are rejected, and it prints
   `smf_reader_selftest: OK (9 corrupt inputs rejected)`.
5. **Given** the tempo reference fixture with one expected value mutated in its first case and one in its last case,
   **When** the tempo oracle self-test runs, **Then** exactly two mismatches are found and the clean fixture passes
   with `tempo_map_oracle: OK cases=5 probes=35 inverse=18`.
6. **Given** a visual interchange document with version 2, version "1" as text, or another schema, **When** the
   visual adapter loads it, **Then** it refuses the document.

---

### User Story 2 - The new oracles cannot link product code unnoticed (Priority: P1)

A maintainer adds a product library or include path to one of the new oracle targets. `governance.oracle_independence`
fails and names the target and the offending library or path.

**Why this priority**: the oracles are worth something only while they share nothing with the product.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.oracle_independence$"`.

**Acceptance Scenarios**:

1. **Given** the build-generated oracle target list, **When** `governance.oracle_independence` runs, **Then** it lists
   every new file-format oracle target, finds no product library, product include directory or product header
   include among them, and passes with its planted cases still detected.
2. **Given** one of the new oracle targets with a planted `mg_core` link or product include directory, **When** the
   check runs, **Then** it fails naming that target (the existing planted cases of the check prove this mechanism).

---

### User Story 3 - The parity of the new oracles is guarded after the Python files are gone (Priority: P1)

After the Python oracles are deleted, `governance.r6_oracle_smf_parity` keeps proving that the C++ oracles give the
verdicts recorded from the Python oracles: on recorded byte-level and fixture cases and on planted defects.

**Why this priority**: without a standing check, a later edit could weaken an oracle with no failing test.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.r6_oracle_smf_parity$"`.

**Acceptance Scenarios**:

1. **Given** a committed valid MIDI file and the reader dump the Python reader produced for it, **When** the parity
   check dumps it with the C++ reader, **Then** the two dumps are byte-identical.
2. **Given** the nine committed corrupt MIDI files, **When** the parity check reads each with the C++ reader, **Then**
   each is rejected with exit 1 and the same reason text the Python reader gave (recorded).
3. **Given** the committed planted tempo fixture, **When** the tempo oracle checks it, **Then** it exits 1 with
   exactly the two recorded mismatch lines.
4. **Given** the committed planted visual interchange documents, **When** the visual adapter checks them, **Then**
   each exits 1 with the recorded refusal line; the clean fixture prints the recorded summary line.
5. **Given** the product's reference exports (production MIDI, visual feed package, CLI bundle), **When** the parity
   check tampers a copy of each (a stem note count, the feed frame count, the manifest note count), **Then** each
   tampered copy exits 1 with the recorded defect line shape, and each clean export passes.

---

### User Story 4 - Test names stay stable and the Python files go in the switching commit (Priority: P2)

The lead merges and gates the feature. The CTest name list is the previous list plus `governance.r6_oracle_smf_parity`;
each Python oracle or harness is deleted in the same commit that switches its CTest registration.

**Why this priority**: gates, the ledger and evidence refer to test names.

**Independent Test**: compare `ctest --preset windows-msvc-release -N` before and after (diff recorded).

**Acceptance Scenarios**:

1. **Given** the test list before the change, **When** the list is taken after it, **Then** the only difference is the
   added `governance.r6_oracle_smf_parity` and the diff is recorded in the evidence.
2. **Given** the switching commit, **When** it is inspected, **Then** `tempo_map_oracle.py`, `visual_adapter.py`,
   `visual_feed_oracle.py`, `bundle_oracle.py` and the two harnesses `test_smf_reader_independent.py` and
   `test_production_oracle_negative.py` are removed in it, and no CTest registration runs
   `smf_reader_independent.py` any more.

### Edge Cases

- A MIDI file with an SMPTE division, a running status without a previous status, or bytes after End Of Track: the
  reader rejects it with a reason; it never reports agreement.
- Equal-pitch overlapping notes: paired first-in first-out per channel and key; version 2 exports must hold none.
- A stem without a file (excluded): its exclusion reason is re-derived from the project (empty or muted).
- An automation lane with a single point, step interpolation or bar-based points: events re-derived as before.
- A visual feed whose audio has zero samples, or cues at the last sample: frame and cue arithmetic keeps floor
  semantics.
- An unreadable or missing input file: the oracle exits non-zero with a message naming the file; never a pass.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The SMF reader and production oracle MUST be a C++20 program that reads MIDI files from the SMF 1.0
  structure alone and performs every check of the Python oracle (stems metadata, hashes and sizes, conductor and track
  chunks, tempo and meter lists, end tick and durations, channels, note spans, same-key overlaps, version 1 and 2
  project note re-derivation, keyswitches and articulation controllers, automation lane events), printing
  `production ok: files=.. notes=.. keyswitches=.. lane_events=.. mismatches=0` (exit 0) or one `MISMATCH` line per
  defect and `production FAILED: ...` (exit 1). It also offers the reader dump of one file in the same JSON form as
  the Python `--dump`, and the reader self-test of FR-006.
- **FR-002**: The tempo map oracle MUST recompute every probe (exact microseconds as a reduced fraction, bar.beat.tick
  position, exact round trip) and every inverse lookup with exact integer fractions and print
  `tempo_map_oracle: OK cases=N probes=M inverse=K` (exit 0) or one `ERROR` line per mismatch (exit 1); its self-test
  MUST prove that the two mutated expectations are detected.
- **FR-003**: The visual adapter MUST refuse every interchange document other than schema `midigenesis.visual-events`
  version 1 (an integer), check times (1e-6 s), energy (recomputed, 1e-9), onsets and the 30 fps frame plan of a fixture (`fixture ok: v1 ...`),
  and check an audiovisual export (manifest, hashes, directory contents, WAV format and length, MIDI tempo map,
  alignment points at 1e-6 s and their sample index, first audible sample within 10 ms of the declared onset) printing `av ok: ...`; failures print `FAIL: ...` and exit 1.
- **FR-004**: The visual feed oracle MUST re-derive the frame count, frame tiling, every section and beat cue (sample,
  frame, seconds) and the referenced file hashes with zero tolerance and print
  `alignment ok: frames=F section_cues=S beat_cues=B mismatches=0` (exit 0) or up to 50 `MISMATCH` lines and
  `alignment FAILED: mismatches=N` (exit 1).
- **FR-005**: The bundle oracle MUST check manifest hashes, MIDI format 1 and division, initial tempo against the
  manifest tempo (0.01 BPM), equal End Of Track ticks over all tracks, balanced note-on/note-off and no stuck notes
  per track, the total note count, the per-track files' format, division and tempo, and the WAV format and duration
  (1 ms), printing `bundle oracle OK: ...` (exit 0) or a failure line (exit 1).
- **FR-006**: The two Python harnesses MUST be folded in: the reader self-test becomes the built-in self-test of the
  C++ reader run by `oracle.smf_reader_selftest`; the tampered-export negative control becomes a CMake script driver
  run by `oracle.production_midi_negative` that tampers copies of the reference export and requires every tampered
  copy to be reported. No harness stays in Python.
- **FR-007**: No oracle of this feature MAY link a product library, use a product include directory, include a product
  header or copy product code; every new oracle target MUST be registered in the oracle target list checked by
  `governance.oracle_independence`, which MUST keep passing.
- **FR-008**: `governance.r6_oracle_smf_parity` MUST check the recorded parity cases of User Story 3 (byte-identical
  dump, nine corrupt-file reasons, planted tempo fixture, planted visual documents, tampered production, feed and
  bundle copies, clean exports) and fail on any verdict that differs from the record.
- **FR-009**: Before a Python file is deleted, its C++ or CMake replacement MUST be run beside it on the current tree
  and on every planted negative case of its tests, with both verdicts (exit code and defect lines) recorded in
  `.autonomy/evidence/MG-861/parity.md`; the deletion and the CTest switch MUST happen in one commit; the CTest name
  list MUST be unchanged apart from the one added test, with the diff recorded. "Identical results" means, per
  case, the same exit code and the same oracle-printed summary and defect lines; text the Python interpreter itself
  generates (a traceback, an operating-system error message, a `KeyError` key repr) has no C++ counterpart, so for
  those cases the exit code is compared and the two texts are recorded side by side. For cases on product exports the
  standing parity test compares the recorded line shape (counts move with product changes); the exact lines of the
  port-time run are in the parity record. Evidence also holds the named-test log and the full Release suite log, each
  with command, exit code, log sha256 and revision.
- **FR-010**: The new code and its build and test scripts MUST be portable: standard C++20, CMake and CTest only; no
  Windows-only headers or calls, no `cmd` or `powershell`; running programs, logs and hashes through CMake and CTest;
  offline, no download, Qt-free, no product source change and no new product diagnostic code. Evidence holds only
  commands, exit codes, counts, defect lines, hashes and revisions (no credentials or private data).
- **FR-011**: Exit codes of the oracles: 0 agreement, 1 at least one mismatch or failure (unreadable or malformed
  input included), 2 usage error. A step that cannot run never counts as a pass. These oracles are repository test
  tooling, not studio CLI commands: the R6-061 JSON envelope and its `result.outcome` field do not apply, and no
  exit code or diagnostic code is added to the R6-061 table.

### Key Entities

- **Oracle target**: a build target that independently re-checks product output; registered in the oracle target list.
- **Reference export**: the product output an oracle check reads (production MIDI export, audiovisual package, visual
  feed package, production bundle, tempo reference fixture, visual interchange fixture).
- **Planted case**: a committed or driver-made input with a known defect and a recorded expected verdict.
- **Parity record**: `.autonomy/evidence/MG-861/parity.md`, the side-by-side Python and C++ verdicts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the current tree all 11 oracle checks pass with the C++ oracles and print the same summary lines as
  the Python oracles did (recorded).
- **SC-002**: 100% of the planted cases (6 tampered production exports, 9 corrupt MIDI files, 2 mutated tempo
  expectations, 3 refused visual documents, the tampered feed and bundle copies) give the recorded verdict.
- **SC-003**: The CTest name list differs from the previous list by exactly 1 added name.
- **SC-004**: 0 CTest registrations run a Python file on these oracle paths; the 4 ported oracle scripts and the 2
  harnesses are deleted.
- **SC-005**: `governance.oracle_independence` and `governance.r6_oracle_smf_parity` pass in the Release suite.

## Assumptions

- `tests/oracles/smf_reader_independent.py` is also imported as a module by the two DAW report comparers under
  `scripts/daw/` (CTest `governance.daw_reaper_reports`, `governance.daw_ableton_reports`), which MG-862 ports to C++
  on top of this feature's C++ SMF oracle. To keep those two tests green, the file stays in the tree until MG-862 as
  that module only (its header says so) and no CTest runs it as an oracle any more (reversible lead decision).
- Two C++ readers are used where the Python oracles had several small SMF scanners: one strict independent SMF reader
  serves the production, bundle and audiovisual checks. On well-formed files it yields the same events; malformed
  files fail in both (exit 1).
- The product keeps writing its reference exports through the existing CLI and test fixtures; the oracles only read.
- The user guides that name a deleted Python oracle (`docs/guides/visual-bridge.md`, `docs/guides/daw-compatibility.md`)
  are updated to name the C++ oracle. The product string in `src/export/visual.cpp` (audiovisual manifest note) is not
  changed (no product source change; it is part of pinned export output); the stale path is a known issue for a later
  product feature.
- Offline only, zero outbound connections, 0 USD; no provider is contacted.
