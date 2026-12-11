# Feature Specification: Kit paired checks and blind listening packet (MG-1045)

**Feature Branch**: `round8/mg-1042-1110-expkit` (spec folder `specs/1045-mg-1045-kit-paired-checks-listening`)

**Created**: 2026-12-09

**Status**: Draft (pipelined: specify..analyze; implement waits for MG-1044 implement)

**Input**: User description: "MG-1045 (F46 KIT-04/05, group G10): independent paired checks (file/lock/intent checks
with the product-side P, D_lock, E and round trip of rev10 section 4 S-3, a field-by-field compare with oracle JSON,
exact paired report with all-attempt denominator using the F33 methods) and the blind listening packet (neutral
labels, key outside the listener folder, ties/neither/not evaluated, no label leakage). Acceptance R8F37-AC03 plus
verification."

Sources: round8-plan.md entry MG-1045; round8-master-plan.md 5.3/5.4 KIT-04 ("independent file/lock/intent checks,
negative metadata/scope faults, exact paired report with all-attempt denominator, separate oracle boundary") and
KIT-05 ("actual paired complete MIDI and optional lawful render, neutral label/key, ties/neither/not evaluated, no
fabricated response"), section 6 R8F37-AC03; `rev10-round8-handoff.md` at 32c168faf section 4 (S-3 product-side P,
D_lock, E and round trip; fold register row for MG-1045), with the S-1 cases T1-T8 and the S-2 table G01-G20 of
sections 2 and 3 as hand goldens.

## Clarifications

### Session 2026-12-09

- Q: What binary outcome per unit does the McNemar count use? → A: The `acceptable` flag of `kit check` for each
  arm's attempt (no-output values for non-ok attempts); other outcomes may be named with `--outcome FIELD` only for
  boolean fields of `mg.kit.check/1`.
- Q: How is the X/Y order of each pair drawn? → A: With the registered generator `mg.kit.order/1` (MG-1043) on the
  two labels, seeded by the packet seed and the pair index, so research can recompute the key.
- Q: Which notes form the lock set L? → A: Tuples on locked tracks whose onset lies in a locked tick range, half-open
  [start, end), at 480 PPQ; a lock entry with no range covers the whole track.
- Q: Which MIDI events are removed from packet copies? → A: Meta text events 0x01-0x07 (text, copyright, track name,
  instrument, lyric, marker, cue point), sequencer-specific 0x7F and SysEx; notes, programs, controllers, tempo and
  metre stay.
- Q: How are zero differences handled in the exact sign test on paired `E` and `D_lock`? → A: Dropped from the test,
  with their count reported beside n and the p-value.

### Session 2026-12-10 (research positions a6)

Source: `docs/lab/research-review-audit/agents-1210/a6-r8-1102-1103-1083h-draft.md` section 1 at research/paper
c2b002b01, adopted as research's positions in `rulings-2026-12-10.md` section 23 (MG-1102 product leg PL-01..PL-05).
These replace the earlier field meanings; S-6 (`s6-golden-cases.md`) R-T1, R-T2, R-P3, R-E1 and rulings 1-3 govern.

- Q: What does `R_scope` mean? → A: S-6 R-E1 and REV-14: 0 when every scope check passes, else `N_scope` (also
  `N_scope` for an invalid or missing output). The number of failing checks is reported as `scope_checks_failed`
  (PL-01, a product spec defect against the protocol).
- Q: Which outputs are invalid? → A: S-6 R-P3 and ruling 3: a missing output, one that fails the strict import, or
  one with `ppq_not_integral` or `track_id_ambiguous`. An invalid output scores O empty, P = 0/|L|, D_lock = |L|,
  E = `E_max`; no rounding rule (PL-02).
- Q: How is a track identified? → A: By its first track-name text only (S-6 R-T2, ruling 1). A track holding notes
  with no name, or with a name another track also has, gives `track_id_ambiguous` (the output is invalid); there is no
  chunk-index fallback in scoring (PL-03). The tuple is (track, program, pitch, onset, duration, velocity) (R-T1).
- Q: What does a program change on a locked track do? → A: It is flagged `locked_program_changed` and the track's
  notes are left out of O (S-6 ruling 2 with second pass A1; PL-04). It is no longer a values-unchanged fault.
- Q: Bytes after End Of Track inside the chunk length? → A: The scoring path (`kit check`) refuses them
  (`midi.data_after_eot`, import failure, invalid output) per S-6 G17; the app's import stays tolerant (PL-05).
- Q: What does `round_trip_ok` mean? → A: S-6's verdict: the output parses with no defect flag. The product write
  and re-import check (O4) is the separate field `reimport_equal`.
- Out of this feature (lead allots a new id): computing `N_base`, `N_scope` and the scope-check verdicts in the
  product (S11-8); `kit check` still takes them as inputs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Product-side lock and edit-cost values (Priority: P1)

For each attempt the kit computes, from the base song, the output song and the brief's lock/scope file, the same
fields the independent oracle writes: `L_size`, `O_size`, `P_num`, `P_den`, `D_lock`, `R_scope`, `N_scope`,
`N_base`, `E`, `acceptable`, `round_trip_ok` and one verdict per scope check. It uses the product's own SMF import and
note comparison, never oracle code.

**Why this priority**: S-3 (the oracle side needs a product side to compare with); KIT-04 independent lock checks.

**Independent Test**: run on the hand-made S-2 cases G01-G20 and S-1 cases T1-T8; compare every field with the hand
table.

**Acceptance Scenarios**:

1. **Given** case G02 (one locked pitch +1, 8 locked notes), **When** `kit check` runs, **Then** `P_num/P_den` = 7/8
   and `D_lock` = 2.
2. **Given** G08 (two identical locked notes, output keeps one), **When** it runs, **Then** P = 1/2 and `D_lock` = 1.
3. **Given** G02 with all three scope checks passing, **When** it runs, **Then** `E` = 2 and `acceptable` is false;
   **Given** G17 (corrupt output) or G20 (no output), **Then** `E` = 50 (`E_max` = `N_base` + `N_scope`).
4. **Given** a 3-track, 24-note fixture, **When** the round-trip check exports and re-imports it, **Then** 24 of 24
   note tuples are equal, `reimport_equal` is true and `round_trip_ok` (valid output) is true.

---

### User Story 2 - Compare product with oracle, field by field (Priority: P1)

`kit compare` reads the product JSON and an oracle JSON of the same canonical fields and lists every case and field
that differ. It never computes values itself.

**Why this priority**: S-3 acceptance (one planted off-by-one reported exactly); "separate oracle boundary".

**Independent Test**: feed equal files (pass), then a product file with `D_lock` 3 instead of 2 on G02.

**Acceptance Scenarios**:

1. **Given** product and oracle JSON equal on every field, **When** `kit compare` runs, **Then** it passes and counts
   the compared cases and fields.
2. **Given** product `D_lock` 3 on G02, **When** it runs, **Then** it reports exactly one mismatch: case G02, field
   `D_lock`, product 3, oracle 2.
3. **Given** a case present in one file only, **When** it runs, **Then** the case is reported `missing_in_oracle` or
   `missing_in_product`, never skipped.

---

### User Story 3 - Exact paired report over all attempts (Priority: P1)

`kit paired` builds the paired table of two arms over the plan's pairing units and reports exact paired results
(counts of both-pass, A-only, B-only, neither; exact McNemar/sign p-value; paired differences of `E` and `D_lock` with
an exact sign test) using the F33 stats methods. The denominator is every planned unit: a unit with a failed,
refused, missing or not-run attempt stays in the table under its intention-to-treat value, and the report says how
many there are.

**Why this priority**: KIT-04 "exact paired report with all-attempt denominator"; S9-14 (failures stay in ITT).

**Independent Test**: a planted two-arm result set of 20 units with known discordant counts (b = 6, c = 1) and two
units with a failed attempt; compare counts and the exact p-value with the hand value.

**Acceptance Scenarios**:

1. **Given** 20 units with b = 6 and c = 1, **When** `kit paired` runs, **Then** it reports b = 6, c = 1 and the exact
   two-sided McNemar p = 0.125 (binomial, n = 7, 1 or fewer of one kind).
2. **Given** 2 units whose B attempt failed, **When** it runs, **Then** the denominator stays 20, those units use the
   no-output values (`E` = `E_max`, not acceptable), and the report lists them by unit.
3. **Given** the same input twice, **When** it runs, **Then** the reports are byte-identical.

---

### User Story 4 - Metadata and scope fault checks (Priority: P2)

The check flags faults the arm should not have caused: a changed tempo map, metre map, track count or GM program
on a locked track, and output notes outside the declared scope region (onset rule half-open [start, end)). A changed
program on a locked track is also a lock violation: that track's notes leave O (S-6 ruling 2, research a6).

**Why this priority**: KIT-04 "negative metadata/scope faults".

**Independent Test**: planted outputs with one fault each.

**Acceptance Scenarios**:

1. **Given** an output whose tempo map differs from the base, **When** `kit check` runs, **Then** it flags
   `tempo_changed` for that attempt and the lock values are still computed.
2. **Given** an output note with onset at the scope end tick, **When** `kit check` runs, **Then** it is outside the
   scope (`out_of_scope_edit`), while a note at the start tick is inside.

---

### User Story 5 - Blind listening packet (Priority: P1)

`kit packet` takes pairs of complete MIDI outputs (same brief, same render settings) from two versions and writes a
listener folder and a separate key file. Each pair gets neutral labels (`X` and `Y`) in a random order from a recorded
packet seed; file names, MIDI meta events and folder layout carry no arm id, seed, build or version. The answer form
offers `X`, `Y`, `tie`, `neither` and `not evaluated`. The key file is written outside the listener folder; the packet
never contains or invents a response.

**Why this priority**: R8F37-AC03.

**Independent Test**: build a packet from 6 planted pairs; scan the listener folder (file names, bytes, MIDI text and
track-name events, the index) for every arm id, seed, build string and version; check the key location; check the
answer form.

**Acceptance Scenarios**:

1. **Given** 6 pairs and packet seed 7, **When** `kit packet` runs, **Then** the listener folder holds 12 MIDI files
   named `pair-01-X.mid` .. `pair-06-Y.mid`, an index and an answer form; the key file is at the given path outside
   the folder.
2. **Given** a key path inside the listener folder, **When** `kit packet` runs, **Then** it refuses
   (`evidence.kit.key_inside_packet`).
3. **Given** source MIDI files with track names or text events naming the arm, **When** the packet is built, **Then**
   those events are removed or replaced in the copies, and a leak scan of the folder finds 0 forbidden strings.
4. **Given** the answer form, **When** it is read, **Then** each pair offers exactly `X`, `Y`, `tie`, `neither`,
   `not evaluated`, all blank.
5. **Given** a pair whose two files differ in render settings or brief id, **When** `kit packet` runs, **Then** it
   refuses that pair (`evidence.kit.pair_unmatched`).

### Edge Cases

- A base or output file that fails the product SMF import (in the scoring path also bytes after End Of Track,
  `midi.data_after_eot`): `E` = `E_max`, `acceptable` false, `round_trip_ok` false, and the import error code is
  recorded.
- An output with `ppq_not_integral` or `track_id_ambiguous`: invalid, scored as a missing output (O empty).
- A locked track whose program changed: `locked_program_changed`, its notes left out of O.
- A base with an unnamed or duplicate-named note track: the base is the reference and is never scored as invalid;
  its `track_id_ambiguous` flag is recorded in `faults[]`.
- A lock set with zero notes: `P` reported as 0/0 with `p_defined: false`, never as 1.
- A locked track missing in the output: all its notes count in `L \ O` (G16: P = 4/8, `D_lock` = 4).
- A unit present in the plan but with no attempt record at all counts in the denominator as `missing`.
- A packet with zero pairs is refused (`evidence.kit.range`); more than 200 pairs is refused.
- Paired report with zero discordant pairs: p = 1, reported, not an error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `kit check --base FILE --output FILE --locks FILE --out FILE` MUST write `mg.kit.check/1` with
  `L_size`, `O_size`, `P_num`, `P_den`, `D_lock`, `R_scope`, `N_scope`, `N_base`, `E`, `E_max`, `acceptable`,
  `round_trip_ok`, `reimport_equal`, `scope_checks_failed`, `scope_checks[]` and `faults[]`, from note tuples (track
  name, program, pitch, onset at 480 PPQ, duration at 480 PPQ, velocity; channel excluded) read with the product SMF
  import, which in this scoring path refuses bytes after End Of Track (`midi.data_after_eot`; the app import stays
  tolerant).
- **FR-002**: L and O MUST be multisets of tuples in the lock set (locked tracks, onset in a locked range [start,
  end), whole track when no range); `P` = |L ∩ O| / |L| as integers; `D_lock` = |L \ O|
  + |O \ L|; `E_max` = `N_base` + `N_scope`; `R_scope` = 0 when every scope check passes, else `N_scope` (S-6 R-E1),
  with the count of failing checks in `scope_checks_failed`; an output is invalid when missing, failing the import,
  or carrying `ppq_not_integral` or `track_id_ambiguous` (S-6 R-P3, rulings 1 and 3), and then O is empty and
  `E` = `E_max`, `R_scope` = `N_scope`; with a valid output `E` = `D_lock` + `R_scope`; a locked track whose program
  changed is left out of O (ruling 2, A1); `acceptable` = `round_trip_ok` and `D_lock` = 0 and `R_scope` = 0. These
  reproduce every row of the S-2 table and the S-6 cases of MG-1102's product leg (research positions a6, 2026-12-10).
- **FR-003**: The re-import check (O4) MUST write the base and the output through the product SMF writer, re-import
  them and compare tuples (`reimport_equal` only when all are equal; false without an output). `round_trip_ok` MUST
  be S-6's verdict: the output parses with no defect flag.
- **FR-004**: The product code of this feature MUST NOT include or link oracle sources (`tests/oracles/**`); its
  expected values in tests come from the hand tables of rev10 sections 2-3, never from oracle output.
- **FR-005**: `kit compare --product FILE --oracle FILE --out FILE` MUST compare the canonical fields per case and
  list each mismatch (case, field, both values) and each case missing on one side; exit 5 on any difference.
- **FR-006**: `kit paired --plan FILE --results FILE --arm-a ID --arm-b ID --out FILE` MUST build the paired table over
  every planned unit, apply no-output values to units whose attempt is not `ok`, report counts on the `acceptable` outcome (or `--outcome` naming another boolean field), the exact two-sided
  McNemar p-value and an exact sign test on paired `E` and `D_lock` differences (zero differences dropped and counted), using the F33 methods in
  mg_evidence, and list non-ok units by unit and status.
- **FR-007**: `kit check` MUST flag `tempo_changed`, `metre_changed`, `track_count_changed` and `out_of_scope_edit`
  (onset half-open [start, end)) as faults without changing the lock values, and `locked_program_changed` (a locked
  track's first program differs), which leaves that track's notes out of O (S-6 ruling 2 with A1).
- **FR-008**: `kit packet --pairs FILE --seed N --out DIR --key FILE` MUST copy each pair as `pair-NN-X.mid` and
  `pair-NN-Y.mid` in an order drawn by `mg.kit.order/1` from the packet seed and pair index, strip meta events 0x01-0x07,
  sequencer-specific 0x7F and SysEx from the copies (notes, programs, controllers, tempo, metre kept), write `index.csv` (pair number, file, bytes, sha256) and
  `answers.csv` (pair, choice blank, allowed `X|Y|tie|neither|not evaluated`), and write the key (pair, label, source
  attempt id, arm, source sha256) only at `--key`.
- **FR-009**: `kit packet` MUST refuse a key path inside or equal to the listener folder, unmatched pairs (different
  brief id or render settings), and pair counts outside 1-200; it MUST end with a leak scan of the listener folder
  for every arm id, attempt id, seed, build id and version string in the key that is at least 4 characters long and
  fail (`evidence.kit.label_leak`) on any hit; shorter strings cannot be scanned without false hits and are listed in
  the packet report as `not_scannable`.
- **FR-010**: The packet MUST NOT contain or produce any listener response; rendering audio is optional and, when
  given, only copies operator-supplied renders under the same neutral names.
- **FR-011**: All commands MUST be Qt-free, network-free, deterministic for the same inputs and seed, and read-only on
  inputs.
- **FR-012**: Tests MUST use planted dev fixtures and hand tables only.

### Key Entities

- **Lock/scope file (`mg.kit.locks/1`)**: locked tracks, locked tick ranges, scope region, `N_scope`, scope-check
  verdicts.
- **Check result (`mg.kit.check/1`)**: canonical fields plus faults.
- **Compare result**: mismatches and missing cases.
- **Paired report (`mg.kit.paired/1`)**: units, statuses, counts, exact p-values, paired differences.
- **Packet**: listener folder (MIDI copies, index, answer form) and key file outside it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** (S-3): the product reproduces every value of the S-2 table (15 rows) and T1-T8 exactly; round trip 24 of
  24 tuples equal.
- **SC-002** (S-3): the planted off-by-one gives exactly 1 mismatch (G02, `D_lock`).
- **SC-003** (KIT-04): the planted 20-unit set gives b = 6, c = 1, p = 0.125, denominator 20 with 2 non-ok units
  listed; two runs byte-identical.
- **SC-004** (KIT-04): each of the 5 planted fault kinds is flagged once; the locked program change gives P 0/8 and
  D_lock 8, the other four leave P 8/8 and D_lock 0.
- **SC-006** (MG-1102 product leg, research a6): with MG-1102's oracle cases, every compared field agrees (no listed
  divergence).
- **SC-005** (R8F37-AC03): 12 files with neutral names; key outside the folder; 0 forbidden strings in the leak scan;
  5 answer options per pair; the in-folder key and the unmatched pair are refused.

## Assumptions

- The REV-14 formulas for `R_scope`, `E` and `acceptable` are those fixed by the S-2 table and S-6 (R-E1, R-P3,
  rulings 1-3, A1); research ruled the earlier differences on 2026-12-10 (a6 section 1, PL-01..PL-05).
- The independent oracle (`mg_oracle_lock`, rev10 S-2) is a separate G11 feature; this feature compares against its
  JSON when present and against the hand table in tests.
- MG-1037 supplies the oracle tuple layer used by that oracle; MG-1047 supplies the paired exact stats methods
  (until then the existing mg_evidence exact binomial is used and named).
- Render-setting equality is read from the attempt records (MG-1044) when present, else from a pair file field.

## Out of Scope

- The oracle implementation itself (G11), any listening study or collected responses, any aesthetic score.
- Promotion records (MG-1046) and controls N1-N4/P1-P2 (MG-1103).
