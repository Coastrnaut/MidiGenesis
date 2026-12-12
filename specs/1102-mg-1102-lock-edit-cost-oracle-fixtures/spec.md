# Feature Specification: Independent locked-material and edit-cost oracle with pinned fixtures G01-G22 (MG-1102)

**Feature Branch**: `round8/mg-1047-1050-oracles` (group G12 agent, plan group G11; spec folder
`specs/1102-mg-1102-lock-edit-cost-oracle-fixtures`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: User description: "MG-1102 (Round 8 G11; REV10 S-2 + S-7): independent O2/O3 locked-material and edit-cost
oracle with pinned fixtures G01-G21. Own oracle target that reads a base SMF, an output SMF (or none) and a lock/scope
file, reusing MG-1037's note-tuple layer, never product code. O2: L and O as multisets of tuples, P as an unreduced
numerator and denominator, D_lock = |L \ O| + |O \ L|; a locked track missing from the output loses all its notes.
O3: R_scope, E = D_lock + R_scope, E_max = N_base + N_scope and the acceptable flag. Cases and rules from research
S-6, including the rulings and the added cases G11b, G11c and G22. Fixtures pinned by sha256; a test runs the oracle
(and the product when available) on each case, and a perturbed run per case fills the mutation log."

Plan entry: `docs/lab/engineering/rounds/round8/round8-plan.md` "#### MG-1102" (Dependency MG-1037; files
`tests/oracles/lock/**` and `tests/oracles/CMakeLists.txt`; shared file order S18; consumers MG-1045 and MG-1059).
Research inputs on `research/paper` (read with `git show`, never checked out):
- `docs/lab/research-review-audit/rev10-round8-handoff.md` at 32c168faf, section 3 (S-2), section 7 (S-6) and section 8
  (S-7); cited as "handoff".
- `docs/lab/research-review-audit/s6-golden-cases.md` at 41942816c, sha256
  `9fad50fa81aa470d30534d5d94f85d395de802cd299e9d40206251d6fb65ff6c` (the same digest MG-1037 cites); cited as "S-6".
- `docs/lab/research-review-audit/goldens-second-pass.md` (research's second pass of 20 S-6 cases, ambiguities A1 and
  A2, and the research lead's rulings on them); cited as "second pass".
- Independence rules R1-R7: `docs/lab/round8/oracle-independence.md`.

## Research positions a6 (2026-12-10)

Source: `docs/lab/research-review-audit/agents-1210/a6-r8-1102-1103-1083h-draft.md` sections 1-2 at research/paper
c2b002b01, adopted as research's positions in `rulings-2026-12-10.md` section 23.

- **G21d** is re-specified by research amendment as a computed KK case (no published example was found): G21
  conventions, 8 quarter notes 62 69 67 64 62 69 67 69 on Piano, scope [0, 3840), pc counts
  [0,0,2,0,1,0,0,2,0,3,0,0], key D major under `kk` (r 0.775059, runner-up G major 0.598471); planted D minor ("AS
  profile used in place of KK"). The hex listing is typed by engineering in G21a-c's form.
- **O5 profile source**: `kk` (Krumhansl-Kessler, Pearson), table `theory-definitions.md` 12.1, the disclosed shared
  derivation; `as` stays retired; the key check runs under the accepted `key.estimate` R2 exception (condition 1:
  product-oracle agreement on KEY shows implementation fidelity only; the KEY goldens carry the weight).
- **Rulings 1-4, A1, A2**: proposed unchanged for P04/P06; "provisional" is dropped by wording note once the P06
  protocol is committed with them.
- **R7 review of PROTOCOL.md**: O1-O3 PASS with three minors (name SMF 1.0 as the one-route standard; state the
  product's method or "not known to the oracle author"; the KEY exception row) and a major (a "Not compared" list
  citing S11-8), all fixed in PROTOCOL.md. The O5 scope-check layer is NOT YET for the 400 USD study (R14 section 2
  alignment under a new MG-1102 follow-up id; product-side scope checks under a MG-1045 amendment id).
- **Product leg PL-01..PL-05**: product-side defects (PL-01 a product spec defect), fixed in MG-1045 `kit check`
  (2026-12-10); `round_trip_ok` split from `reimport_equal`. `product-divergences.json` keeps them under `resolved`.
- **Scope (FR-015)**: the same branch edits `include/midigenesis/midi/smf.h`, `src/midi/smf.cpp` and
  `tools/evidence/kit/verify/check.cpp`; those changes belong to MG-1045 (its tasks T024-T025), not to this feature,
  whose files stay under `tests/oracles/lock/`, `tests/fixtures/pins-manifest.json` and its spec folder.
- **MG-1049/MG-1050**: no amendment; the counting checks of S-4 item 2 live in this feature's FR-008 (wording note
  for MG-1050).

## Background

Round 8 measures two things about a generated or edited song against its base song: how much locked material
survived (O2) and how much the edit cost (O3). No product code computes these today (handoff section 3, finding); the
product computation is MG-1045 (handoff S-3). Before either side is trusted, an independent oracle must compute them
from the files alone, and a set of hand-computed cases (S-6), checked twice by research, must pin the expected values.

This feature delivers that oracle, the case fixtures as small SMF files with one expectations file, all pinned by
sha256, a test that runs the oracle on every case and rejects every planted wrong value, and the hook for the product
side once MG-1045 provides it.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended reversible default (lead decision under the owner's standing rule),
recorded for research's R7 review before implement.

- Q: The handoff says "21 of 21 cases"; S-6 has G01-G22 with sub-cases (G10a-c, G11b-c, G12a-b, G18b, G21a-d) and
  G17 over nine files. What is counted? → A: A case group is one G number G01-G21 (21 groups, the handoff count); a
  group passes when every sub-case and file in it passes. G22 (added by the rulings) is reported as a separate
  group, so the report reads "21/21 S-6 groups, G22 1/1". G21d is research's computed KK case (research positions
  a6, below) and counts inside G21 with a-c (FR-013).
- Q: What is "the fixture manifest sha256 equal to the S-6 hand-off value"? → A: S-6 states no single manifest
  digest. The check is: (1) the expectations file names the S-6 source digest
  `9fad50fa…ff6c` and the test refuses any other; (2) the nine G17 corrupt files equal the sha256 values listed in
  S-6 G17; (3) every fixture this feature adds is pinned in its own manifest, which the test re-hashes (FR-010).
- Q: The product side (MG-1045, S-3) does not exist yet. What does "pass on both sides" mean now? → A: The test runs
  the oracle side on every case and accepts an optional product command; without one, the product leg is reported
  "product: not run (MG-1045)" and is never counted as passed. MG-1045 adds the product command; the same case and
  perturbed runs then apply to it (FR-011).
- Q: Who decides the key label for G21, given the key method is placed in MG-1049/MG-1050 (handoff S-4)? → A: The
  lock oracle reports the scope track's pitch-class counts (checked against S-6's counts) and writes the scope notes
  in the theory oracle's input format; the test runs the independent theory oracle (MG-1049, key estimate with the
  KK profile) on them and compares the label. No second key method is written here (FR-009).
- Q: Which scope checks does this oracle compute? → A: The closed list after the owner's S-12 decision: GM program,
  pitch range, notes per bar, bar count (computed here from the tuples) and key and mode (by the theory oracle, as
  above). Chord-at-bar is dropped and chord symbols are never checked (S-6 owner placements) (FR-008).
- Q: Is `round_trip_ok` the product re-import comparison (O4)? → A: No. Here it is S-6's definition: the output
  parses with no defect flag (S-6 section 1). The product re-import comparison is O4 in MG-1045.
- Q: Does this feature extend the independence guard with a strict-folder kind for the lock folder? → A: No. The
  oracle is registered in the guard's real list (link and include rules apply); a strict-folder kind would edit
  `cmake/OracleIndependence.cmake`, which MG-1048 and MG-1049 T020-T022 change after MG-1042 (shared file order S18).
  The planted-case count therefore stays unchanged. The lock folder still carries a PROTOCOL.md with the rule (c)
  fields so the folder can be made strict later without new text (FR-014).
- Q: Which tracks can make an output `track_id_ambiguous`: only locked and scope tracks, or any track? → A: Any track
  that holds notes, file-wide, as ruling 1 says ("the file is scored as invalid output") and as MG-1037's tuple layer
  flags it; a track with no notes (for example an unnamed conductor track) has no tuples and is never flagged (FR-004).
- Q: Do the `unclosed_note` and `unmatched_off` flags make an output invalid? → A: No. Only `ppq_not_integral`,
  `track_id_ambiguous` and a parse error do (ruling 3); an unclosed note is ended at end of track and scored (R-P1), an
  unmatched note-off is ignored; both flags are reported (FR-006).
- Q: What if the base file itself carries an invalid-output flag? → A: The case is refused with exit 5 (`validation
  error: base <flag>`); the base is the reference and is never scored as invalid (Edge Cases).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lock preservation and edit cost computed independently from the files (Priority: P1)

A research analyst scoring a study arm needs P (how much locked material survived), D_lock (how many locked notes were
lost or added) and the edit cost E for a base song, an output song and the lock and scope that applied, from a
program that never used product code, so that a disagreement with the product means a product or oracle defect, not
a shared one.

**Why this priority**: every lock and edit-cost claim of the Round 8 studies (MG-1045 KIT-04, MG-1059) rests on these
numbers; without an independent value the product's own numbers cannot be checked.

**Independent Test**: run the oracle on the B0 base with LK-A and SC-A and each G01-G07 output; compare P, D_lock,
R_scope, E and acceptable with S-6.

**Acceptance Scenarios**:

1. **Given** the base B0, lock LK-A, scope SC-A and an output equal to B0 (G01), **When** the oracle runs, **Then** it
   reports P = 8/8, D_lock = 0, SC1-SC3 fail, R_scope = 4, E = 4, round_trip_ok = true, acceptable = false.
2. **Given** a locked note changed by one unit in pitch, velocity, onset or duration (G02-G05), **Then** P = 7/8,
   D_lock = 2 and E = 6 for each.
3. **Given** a locked note deleted (G06) or a note inserted in a locked track (G07), **Then** P = 7/8, D_lock = 1,
   E = 5 and P = 8/8, D_lock = 1, E = 5 respectively.
4. **Given** two identical locked notes in the base and one in the output (G08), **Then** P = 1/2 and D_lock = 1
   (multiset, not set).
5. **Given** a locked track missing from the output (G16), **Then** P = 4/8 (never reduced to 1/2), D_lock = 4, E = 8.
6. **Given** the scope rewritten so all checks pass and the locks intact (G18), **Then** E = 0 and acceptable = true;
   with one locked pitch changed as well (G18b), P = 7/8, D_lock = 2, R_scope = 0, E = 2, acceptable = false; with
   one scope check failing (G19), R_scope = 4 (N_scope, not the count of failed checks), E = 4.

---

### User Story 2 - File-level edge cases scored by the stated rules (Priority: P1)

The analyst needs files that differ only in encoding, resolution, track order, channel or tempo to score as equal,
and invalid or missing outputs to score as the worst case, never as a pass.

**Why this priority**: a product that writes different but equivalent bytes must not be penalised, and a broken
output must never count as preserving its locks.

**Independent Test**: run the oracle on G09-G15, G17 and G20-G22 and compare with S-6.

**Acceptance Scenarios**:

1. **Given** the same music at 960 PPQ (G09) or at 384 PPQ with every tick divisible by 4 (G10a), **Then** P = 8/8,
   D_lock = 0, E = 4 and no defect flag.
2. **Given** one tick that does not scale to 480 PPQ exactly (G10b at 384, G10c at 960), **Then** exactly one
   `ppq_not_integral` flag with track, tick and division, no rounded tuple, and the output is invalid: P = 0/8,
   D_lock = 8, E = E_max = 16, round_trip_ok = false.
3. **Given** the tracks reordered (G11), the locked track's channel changed (G12a) or the tempo map changed (G13),
   **Then** P = 8/8, D_lock = 0, E = 4; G13 also reports the tempo map as changed (2 entries against 1).
4. **Given** a locked track with no name (G11b) or two tracks with the same name (G11c) in the output, **Then** flag
   `track_id_ambiguous` and the invalid-output values P = 0/8, D_lock = 8, E = 16.
5. **Given** the locked track's program changed (G12b), **Then** flag `locked_program_changed`, the track's notes are
   left out of O (second pass ruling A1), P = 4/8, D_lock = 4, E = 8.
6. **Given** two encodings of the same notes with overlapping same-pitch notes (G14 plain and running status), **Then**
   both give the three tuples of S-6 (first-in, first-out pairing) and P = 3/3, D_lock = 0.
7. **Given** a region lock [960, 3840) on all tracks (G15), **Then** membership is by onset only: |L| = 8, P = 8/8,
   D_lock = 0.
8. **Given** each of the nine corrupt files (G17) or no output file (G20), **Then** P = 0/8, D_lock = 8, E = 16,
   round_trip_ok = false, acceptable = false; for G17 the parse reason is reported.
9. **Given** an empty lock set with output equal to B0 (G22), **Then** P is reported as undefined (0/0, never 1),
   D_lock = 0, E = 4.

---

### User Story 3 - Pinned cases and a mutation log that both sides must pass (Priority: P1)

A reviewer needs the cases as committed files pinned by sha256, a test that runs every case and every planted wrong
value, and a log that shows each wrong value was rejected with the field named, so the oracle's agreement cannot come
from loose comparison.

**Why this priority**: R3 (pinned goldens) and the mutation log are the independence evidence when no earlier oracle
exists (R4 not applicable).

**Independent Test**: run the lock oracle test; read its log and its final line.

**Acceptance Scenarios**:

1. **Given** the committed fixtures and expectations, **When** the test runs, **Then** every fixture's sha256 matches
   its manifest, the expectations name the S-6 digest, the nine G17 files match S-6's digests, and the final line
   reads `oracle lock contract: 21/21 S-6 groups, G22 1/1, <k>/<k> planted values rejected, <m>/<m> mutations
   caught; product: not run (MG-1045)`.
2. **Given** each row of the S-6 mutation log plus the planted values of G11b, G11c and G22, **When** the planted value
   replaces the expected value, **Then** the comparison fails and names the field; a planted value that is accepted
   fails the test.
3. **Given** a test-only defect switch in the oracle (first-in-last-out pairing, overlap membership, set instead of
   multiset, reduced fraction, matching by chunk index), **When** the test runs it, **Then** at least one case fails for
   each switch.
4. **Given** a product command (once MG-1045 provides it), **When** the test is given it, **Then** the product is run
   on every case and every planted value with the same comparison, and the product leg is reported with its counts.

---

### User Story 4 - The key scope check uses the independent theory oracle (Priority: P2)

The analyst needs G21's key label checked without a third key method in this oracle.

**Why this priority**: the key check is one of the five scope checks; its method belongs to MG-1049 (handoff S-4).

**Independent Test**: run the G21 sub-cases through the test.

**Acceptance Scenarios**:

1. **Given** G21a, G21b and G21c, **When** the lock oracle runs, **Then** it reports the scope pitch-class counts of
   S-6 (G21a C5 D1 E2 F1 G3 A2 B2; G21b A5 C2 D1 E3 F2 G#2 B1).
2. **Given** the scope notes written in the theory oracle's input format, **When** the theory oracle estimates the key
   with the KK profile, **Then** the labels are C major, A minor and C major (the G21c key signature is ignored).

### Edge Cases

- A note-on with no note-off in the output ends at the track's end-of-track tick with flag `unclosed_note` and is
  still scored (S-6 R-P1); it does not make the output invalid.
- An output with the lock set empty and no scope: P is 0/0 and E fields are not reported.
- A case without a scope (G08, G14, G15): the O3 fields (R_scope, E, E_max, acceptable) are reported as not scored,
  never as 0.
- A lock entry naming a track the base does not have: a case error (exit 5), not a score.
- A lock/scope file with an unknown field or a negative tick: a case error (exit 5).
- A scope range that is not a whole number of bars at the base metre: a case error (exit 5).
- The base itself invalid (`ppq_not_integral`, `track_id_ambiguous` or a parse error): a case error (exit 5,
  `validation error: base <flag>`); only the output may be invalid.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A separate oracle program (`mg_oracle_lock`) MUST exist under `tests/oracles/lock/`, registered as an
  oracle target, using only the C++ standard library and the independent oracle sources MG-1037 provides (the SMF
  reader and the note-tuple layer in `tests/oracles/fileformat/`); it MUST NOT link, include or copy product code (R1).
- **FR-002**: The command MUST be `mg_oracle_lock score --base BASE.mid [--output OUT.mid] --case CASES.json --id ID
  [--theory-notes FILE]` printing one canonical JSON result; a missing `--output` means "no output" (G20). A second
  command `mg_oracle_lock compare RESULT.json CASES.json ID [--planted]` compares a result with the case's expected
  values (or with its planted value) field by field and names each mismatching field (contracts/oracle-lock-cli.md). Exit codes: 0 scored (whatever the score),
  2 usage, 3 I/O on the base or case file, 5 case validation, 1 internal.
- **FR-003**: Tuples MUST follow S-6 R-T1, R-P1, R-P2 and R-R1 through MG-1037's tuple layer: (track id, program,
  pitch, onset, duration, velocity) at 480 PPQ, channel excluded, first-in first-out pairing, no rounding.
- **FR-004**: Track identity MUST follow S-6 ruling 1: the track id is the track-name text; an output in which any
  track holding notes is unnamed, or two such tracks share a name, is flagged `track_id_ambiguous` and scored as
  invalid output. A locked
  track found by name whose program differs from the base is flagged `locked_program_changed` and its notes are left
  out of O (second pass A1).
- **FR-005**: O2 MUST compute L (base tuples in any lock entry: a named track, a tick range [start, end) by onset, or
  both), O (output tuples in the same lock entries, matched by track name), |L ∩ O| = Σ min(l, o),
  |L \ O| = Σ max(0, l - o), |O \ L| = Σ max(0, o - l) by a sorted merge of the two tuple lists, P as `P_num/P_den`
  never reduced, and D_lock = |L \ O| + |O \ L|. A locked track missing from the output contributes all its notes to
  L \ O. With |L| = 0, P is reported as undefined `0/0`, never 1 (ruling 4).
- **FR-006**: An invalid output (parse error, `ppq_not_integral`, `track_id_ambiguous`) or a missing output MUST score
  O = empty: P = 0/|L|, D_lock = |L|, round_trip_ok = false, E = E_max (ruling 3); the flag or parse reason is
  reported. The flags `unclosed_note` and `unmatched_off` are reported but do not make an output invalid.
- **FR-007**: O3 MUST compute N_base (all base notes), N_scope (base notes of the scope track with onset in the scope
  range), E_max = N_base + N_scope, R_scope = 0 when every scope check passes and N_scope otherwise, E = D_lock +
  R_scope, and acceptable = round_trip_ok and D_lock = 0 and every check passes. Without a scope these fields are
  reported as not scored.
- **FR-008**: Scope checks MUST be computed on the output's scope-track tuples, found by track name: `program`
  (first program equals a value), `pitch_range` (every pitch in [min, max]), `notes_per_bar` (notes in range divided
  by bars in range, compared exactly as rationals against decimal bounds), `bar_count` (bars spanned by the range at
  the base metre). A scope track missing from the output fails every check. Chord-at-bar and chord symbols are not
  checked.
- **FR-017**: The result MUST report the base and output tempo-map entry counts and whether the tempo maps differ
  (G13: 1 against 2, changed); the tempo map never enters P, D_lock or E.
- **FR-018**: For an output that fails to parse (G17), the result MUST carry the parse reason, and the test MUST compare
  it with the reason MG-1037's SMF oracle gives for the same file (`mg_oracle_smf --check`), so "its current reason"
  (S-6 G17) is a compared value.
- **FR-009**: For a `key` scope check the oracle MUST report the scope's pitch-class counts and write the scope notes
  in the theory oracle's input format (`--theory-notes FILE`); the key label comes from `mg_oracle_theory` (MG-1049)
  run by the test, never from a key method in this program.
- **FR-010**: The fixtures MUST be committed under `tests/oracles/lock/contract/` as hand-typed hex listings with the
  SMF files derived from them, one expectations file (`expected.json`) holding every case's expected values, its
  derivation reference and its planted wrong value, and `manifest.sha256` pinning every fixture and the
  expectations file. G09, G10a-c, G14 and G17 are read from MG-1037's fixtures (`tests/oracles/fileformat/contract/mid`
  and `tests/oracles/fileformat/planted`), not copied. The expectations file names the S-6 source digest
  `9fad50fa81aa470d30534d5d94f85d395de802cd299e9d40206251d6fb65ff6c`; the test refuses a different digest and refuses
  a G17 file whose sha256 differs from S-6's list.
- **FR-011**: A test (`oracle.lock_contract`) MUST run the oracle on every case, compare the listed fields exactly
  (integers and the P fraction as two integers), run one perturbed comparison per planted value that must fail
  naming the field, run each oracle defect switch expecting at least one failing case, and accept an optional
  product command (`-DPRODUCT=`) run on the same cases and planted values; without it the product leg is reported
  "product: not run (MG-1045)" and is never counted as passed.
- **FR-012**: The oracle MUST have test-only defect switches (`--plant lifo|overlap|set|reduce|index`), used only by
  the test; consumers never pass them.
- **FR-013**: The test's final line MUST be `oracle lock contract: <g>/21 S-6 groups, G22 <n>/1, <k>/<k> planted
  values rejected, <m>/<m> mutations caught; product: <status>` and pass only with 21/21, 1/1 and all planted values
  and mutations caught. G21d is research's computed KK case (research positions a6) and counts inside G21.
- **FR-014**: `tests/oracles/lock/PROTOCOL.md` MUST record the author, date, sources read (S-6, second pass, the
  handoff, SMF 1.0, MG-1037's oracle sources), sources not read (the product SMF, lock, export and MG-1045 code), the
  R1-R7 table (R2: sorted merge on the oracle side, the product's method to be named by MG-1045; R4 not applicable,
  "R3 and the mutation log carry the weight"; R5 no shared constants; R6 exact integers; the key check under the
  accepted `key.estimate` R2 exception), the divergence rule, the product leg's "Not compared" list (N_base,
  N_scope, E_max, every scope-check verdict, `reimport_equal`; S11-8) and the open items (R14 alignment of the
  scope-check layer, P06 confirmation of the rulings, product-side scope checks).
- **FR-015**: No file under `src/`, `include/`, `scripts/experiments/`, `tests/oracles/fileformat/` (MG-1037's files
  are read, not edited) or `cmake/OracleIndependence.cmake` changes in this feature.
- **FR-016**: The oracle and its test MUST read only committed files named on their command lines (the case files,
  MG-1037's fixtures); no product binary is run unless `-DPRODUCT=` is given, and no experiment output, `out/` or
  holdout path is read.

### Key Entities

- **Case**: one S-6 case or sub-case: base file, output file (or none), lock entries, optional scope with checks,
  expected values, derivation reference, planted wrong value.
- **Lock entry**: a track name, a tick range [start, end), or both; the lock set is the union of the entries.
- **Scope**: one track name, a tick range and a closed list of checks.
- **Result**: flags, round_trip_ok, P_num and P_den, |L ∩ O|, |L \ O|, |O \ L|, D_lock, N_base, N_scope, check
  verdicts, R_scope, E, E_max, acceptable, tempo map summary, pitch-class counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 21 of 21 S-6 case groups (G01-G21, every sub-case and every G17 file) and G22 match their expected values
  exactly on the oracle side.
- **SC-002**: 100% of planted wrong values (the 26 S-6 mutation-log rows plus G11b, G11c, G22 and G21d: 30) are
  rejected with the field named; 5 of 5 defect switches make at least one case fail.
- **SC-003**: Every fixture's sha256 matches the committed manifest, the expectations name the S-6 digest
  `9fad50fa…ff6c`, and the nine G17 files equal S-6's digests.
- **SC-004**: The product leg is reported as not run until a product command exists; it is never counted as a pass.
- **SC-005**: No diff under the folders of FR-015; the test finishes within its 300-second timeout.

## Assumptions

- MG-1037's tuple layer (`readTuples`, `inRegion`, its flags) is final on this branch (merged from dcccaded1) and is
  reused as source, not edited.
- S-6's rulings are provisional until P04/P06 (research proposes them unchanged, a6 2.2); a changed ruling changes the
  expectations file before it is re-pinned, never silently.
- The base song's metre for bar arithmetic is 4/4 at 480 PPQ (1,920 ticks a bar) in every S-6 case; the oracle reads
  the first time signature of the base and refuses a case whose scope range is not a whole number of bars (exit 5).
- The product computation (S-3) arrives with MG-1045; its command shape is set there and passed to this test.
