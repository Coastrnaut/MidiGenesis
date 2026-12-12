# Feature Specification: SMF oracle contract byte fixtures, error offsets and note tuples

**Feature Branch**: `round8/mg-1037-1041-smf` (group G9; spec folder `specs/1037-mg-1037-smf-oracle-contract-byte-fixtures`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1037 (Round 8, handle F11-1, group G9, wave 2). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F11-AC01, R8F11-AC02 and R8F11-AC05
(round8-master-plan.md section 6). Plan predecessors MG-1018 and MG-1023. Folds (fold register,
`docs/lab/engineering/rounds/round8/planning/fold-register.md` on round8/integ): S-1 note-tuple layer (research handoff
`docs/lab/research-review-audit/rev10-round8-handoff.md` section 2, cited "H10"), the track-identity ruling (PM relay
about 20:00), and S-6 byte fixtures G09, G10 (384 PPQ), G14 and G17 (`docs/lab/research-review-audit/s6-golden-cases.md`
on research/paper at 41942816c, sha256 9fad50fa81aa470d30534d5d94f85d395de802cd299e9d40206251d6fb65ff6c, cited "S6").
Consumers: MG-1038 (product-side compare), MG-1102 (lock and edit-cost oracle, reads G09, G10, G14 and G17 from this
feature's fixtures), MG-1045 (independent file checks).

**Scope boundary.** Only the independent SMF oracle in `tests/oracles/fileformat/` and its tests change. No product
file (src/, include/) changes. The oracle stays independent: standard library only, no product include, link or copied
code (`governance.oracle_independence`). The author of this feature does not read the product SMF reader or writer.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default (lead rule "never stop a run to ask").

- Q: When one note's tick does not scale to 480 PPQ, does the whole file lose its tuples or only that note? → A: Only
  that note yields no tuple; the file carries the `ppq_not_integral` flag, and scoring the file as invalid is the
  consumer's rule (MG-1102, S6 R-P3).
- Q: Which byte offset does a refusal name? → A: The 0-based file offset of the first byte that cannot be accepted:
  the fifth byte of a too-long VLQ, the chunk end for a VLQ or event cut by the chunk end, the data byte for running
  status without a status, the bad data byte for a high-bit data byte, the 8-byte chunk header start for a chunk that
  overruns the file, 0 for a bad magic, 4 for a bad header length, 12 for an SMPTE division, 8 for an unknown format,
  and the file size for a track-count mismatch.
- Q: Which tracks are checked for a missing or duplicate track name? → A: Only tracks that hold at least one note-on;
  a conductor track without notes never raises `track_id_ambiguous`.
- Q: How are the S6 events that S6 gives only as an event list (B0, B8 conductor, G09, G10) encoded as bytes? → A: S6's
  plain encoding: a status byte on every event, no running status, note-off 0x8n with velocity 64, events in S6's
  listed order, time signature 4/4 as `FF 58 04 04 02 18 08`, tempo as `FF 51 03` with three big-endian bytes, track
  names as `FF 03`; every hex listing shows each event with its delta so a reviewer can recount it.
- Q: How large is the mutation run? → A: Seed 1037, 64 single-byte mutations per contract fixture (a fixed linear
  congruential generator picks byte position and XOR value), every input read or refused; inputs are at most a few
  hundred bytes, so memory stays bounded by the file size.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hand-built contract fixtures with expected events (Priority: P1)

An independent QA engineer needs a small set of MIDI files whose every byte was typed by hand from the SMF 1.0
structure, each with an expected result written before any code ran. The engineer runs the contract check: each
fixture is read by the independent oracle and its header, chunk lengths, division, events, end-of-track and note
tuples are compared with the hand-written expectation.

**Why this priority**: R8F11-AC01 and R8F11-AC02 need a reference that does not come from the product writer; MG-1038
and MG-1102 build on these fixtures.

**Independent Test**: Run `oracle.smf_contract`; every fixture's bytes match the pinned digest and its oracle reading
matches the hand-written expectation; one planted wrong expectation per fixture family is rejected.

**Acceptance Scenarios**:

1. **Given** fixture `ac01_format1_three_tracks` (format 1, 3 tracks, division 480: a conductor track with tempo
   500000 and 4/4, and two note tracks), **When** it is read, **Then** the header (format 1, 3 tracks, division 480),
   each chunk's declared length, every event with its absolute tick, and the end-of-track tick of every track equal the
   hand-written list.
2. **Given** fixture `ac02_vel0_off` (note-on key 60 velocity 100 at tick 0, note-on key 60 velocity 0 at tick 480),
   **When** it is read, **Then** exactly one note results, onset 0 and duration 480, velocity 100.
3. **Given** fixture `ac02_missing_off` (note-on key 60 at tick 0, no note-off, end of track at 1920), **When** it is
   read in reporting mode, **Then** the note ends at 1920 (duration 1920) and the flag `unclosed_note` names the track
   and tick 0; the strict mode keeps refusing the file as before.
4. **Given** fixture `ac02_unmatched_off` (a note-off key 62 with no earlier note-on), **When** it is read in reporting
   mode, **Then** no note is produced for it and the flag `unmatched_off` names the track, tick and key.

---

### User Story 2 - Bounded refusal with byte offset and status (Priority: P1)

When a file is malformed, the engineer needs to know where: the byte offset of the fault, the track and the status
byte in effect, next to the existing reason text, without the reader crashing or using memory out of proportion to
the file.

**Why this priority**: R8F11-AC05; without offsets a refusal cannot be checked against a hand count of bytes.

**Independent Test**: Run `oracle.smf_contract`; each malformed fixture is refused with the expected reason, byte
offset, track and status; the fixed-seed mutation run finishes with no crash and every input either read or refused.

**Acceptance Scenarios**:

1. **Given** fixture `ac05_vlq_too_long` (a delta of five continuation bytes), **When** it is checked, **Then** it is
   refused with reason `variable-length quantity longer than 4 bytes`, the byte offset of the fifth VLQ byte, track 0
   and status `none`.
2. **Given** fixture `ac05_vlq_past_chunk` (a VLQ whose continuation runs to the end of the chunk), **Then** reason
   `truncated variable-length quantity` with the offset of the chunk end.
3. **Given** fixture `ac05_running_after_meta` (a data byte right after a meta event, relying on running status that
   the meta cancelled), **Then** reason `running status without a previous channel status`, the offset of the data
   byte and status `none`.
4. **Given** fixture `ac05_data_high_bit` (a note-on whose second data byte has the high bit set), **Then** reason
   `data byte with high bit set`, the offset of the bad data byte (the velocity byte here) and status `0x90`.
5. **Given** fixtures `ac01_truncated_chunk` (an MTrk declaring more bytes than remain) and `ac01_oversize_chunk`
   (declared length 0xFFFFFFF0), **Then** both are refused with reason `chunk overruns file` at the offset of the chunk
   header, before any buffer of the declared size is made.
6. **Given** the nine committed `planted/corrupt_*.mid` files, **When** they are checked, **Then** each keeps its
   current reason text and also reports an offset; `governance.r6_oracle_smf_parity` still reports 23/23 with the
   recorded exact texts.
7. **Given** the fixed-seed mutation run (seed and count recorded in the test), **When** each mutated copy of the
   contract fixtures is read, **Then** every copy is either read or refused with a reason and an offset inside the
   file, and the run reports the counts.

---

### User Story 3 - Note tuples at 480 PPQ for lock and edit oracles (Priority: P1)

A research oracle (MG-1102) needs each file reduced to note tuples it can compare as multisets: track id, program,
pitch, onset and duration at 480 PPQ, and velocity, with defects flagged instead of hidden.

**Why this priority**: fold S-1; MG-1102 and MG-1045 depend on it, and the S-6 goldens G09, G10, G14 and G17 are
expressed in it.

**Independent Test**: `mg_oracle_smf --tuples FILE.mid` on the H10 planted cases T1-T8 and the S-6 fixtures prints
the hand-written canonical JSON byte for byte.

**Acceptance Scenarios** (H10 section 2, values verbatim):

1. **T1**: format 1, 960 PPQ, one note key 60 on at 960, off at 1440, velocity 90, track named, program 0 → one tuple
   onset 480, duration 240, velocity 90, program 0.
2. **T2**: the same music at 480 PPQ → tuple JSON byte-identical to T1's (division is not in the tuple output body).
3. **T3**: 384 PPQ, a note on at tick 1 → flag `ppq_not_integral` with tick 1 and division 384; no tuple for that
   note is produced (no rounding).
4. **T4**: one channel, key 64: on@0, on@100, off@200, off@300 → tuples (64, onset 0, duration 200) and (64, onset 100,
   duration 200) (first in, first out).
5. **T5**: T4's notes written with running status and velocity-0 note-ons as offs → tuples identical to T4's.
6. **T6**: note on at 0, no off, end of track at 1920 → duration 1920 and flag `unclosed_note` with tick 0.
7. **T7**: region [960, 1920) and notes with onsets 959, 960, 1919, 1920 → only the notes at 960 and 1919 are inside.
8. **T8**: T1 with the note's channel changed from 0 to 5 → identical tuples.
9. **G09** (S6): B0 at 960 PPQ with every tick doubled → the twelve B0 tuples, no flag.
10. **G10a** (S6): B0 at 384 PPQ with every tick × 4/5 → the twelve B0 tuples, no flag. **G10b**: G10a with p4's on at
    2305 → exactly one flag `ppq_not_integral` (track Piano, tick 2305, division 384) and no rounded tuple.
    **G10c**: G09 with p4's on at 5761 → one flag `ppq_not_integral` (Piano, 5761, 960).
11. **G14** (S6): the plain-encoded and the running-status files (bytes verbatim from S6) both give
    (Piano, 0, 64, 0, 200, 100), (Piano, 0, 64, 100, 200, 90), (Piano, 0, 67, 480, 480, 100).
12. **G17** (S6): each of the nine `planted/corrupt_*.mid` files (sha256 values as listed in S6) fails to read with its
    current reason; `--tuples` prints the refusal and no tuple.
13. **Track identity**: a file whose second note track has no name, and a file with two tracks named "Piano", each give
    flag `track_id_ambiguous` naming the affected track indexes; the tuples still carry the track index as a separate
    field so ties are broken by index with the flag kept.

---

### Edge Cases

- A file with tracks but no notes: tuple list empty, no flag.
- A note-on velocity 0 with no open note of that key: flag `unmatched_off` (reporting mode), never a tuple.
- Two notes with the same key and the same onset (B8 style): both tuples kept (multiset), FIFO pairing.
- A meta or SysEx event between channel events: running status is cancelled after it (existing behavior).
- A division with the SMPTE bit set: refused as today (`SMPTE division not supported by this oracle`), offset 12.
- Ticks beyond 2^40 or a zero-length MTrk: a zero-length MTrk is refused as `track without End Of Track`; tick sums
  stay within 64-bit range because each delta is at most 4 VLQ bytes (2^28 - 1) and the file is finite.
- An empty program list for a track: program `none` in the tuple output.
- The tempo track's events are not tuples; tempo and meter maps are printed apart in the `--tuples` output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The contract fixtures MUST be hand-typed byte listings (hex text with comments) from which the committed
  `.mid` files are produced by the oracle's own hex reader; no fixture byte is written by product code.
- **FR-002**: A pinned manifest MUST list the sha256 of every committed fixture `.mid`; the contract check MUST refuse a
  mismatch, and MUST check that each `.mid` equals the bytes of its hex listing.
- **FR-003**: The S-6 cases G09, G10a, G10b, G10c and G14 (both encodings) MUST be fixtures with the byte content
  given or derived verbatim in S6; G17 MUST reuse the nine existing planted corrupt files unchanged with the S6 sha256
  values checked.
- **FR-004**: Every oracle refusal MUST carry a byte offset (0-based, from the start of the file), the track index
  (-1 for the header), and the status byte in effect (or `none`), in addition to the existing reason text.
- **FR-005**: The existing reason texts, the `--dump` output and the `--self-test` output MUST stay byte-identical, so
  `governance.r6_oracle_smf_parity` stays at 23/23.
- **FR-006**: A new check mode MUST print one refusal line `<reason> at offset <N> (track <T>, status <S>)` or an
  `ok` line with format, division, track count and each chunk's declared length.
- **FR-007**: The oracle MUST refuse a chunk whose declared length exceeds the remaining bytes before making any
  buffer of that length (truncated and oversize cases); the decision uses only the declared length and the count of
  remaining bytes, so the oversize fixture (declared 0xFFFFFFF0, a few bytes present) is refused at once.
- **FR-008**: A reporting pairing mode MUST return notes plus `unmatched_off` and `unclosed_note` lists instead of
  failing; the existing strict pairing stays unchanged.
- **FR-009**: Pairing MUST treat a note-on with velocity 0 as a note-off and pair same-channel same-key notes first in,
  first out; an unclosed note ends at its track's end-of-track tick.
- **FR-010**: The tuple layer MUST produce per note (track id, track index, program, pitch, onset, duration, velocity)
  with onset and duration at 480 PPQ by integer arithmetic t × 480 / division, onset and off scaled separately; a
  remainder sets `ppq_not_integral` (track, tick, division) for that file and the affected note yields no tuple. Tempo
  and meter event ticks are scaled the same way; a remainder there sets the same flag on that track and drops that map
  entry.
- **FR-011**: Channel MUST NOT be part of the tuple; the program is the track's first program change, or `none`.
- **FR-012**: The track id MUST be the text of the track's first track-name meta event; the track index MUST be a
  separate recorded field never used as the key; among tracks holding at least one note-on, a missing name or a name
  shared by two or more tracks MUST set `track_id_ambiguous` listing the track indexes.
- **FR-018**: Every refusal offset MUST follow the offset rule in Clarifications (first byte that cannot be accepted).
- **FR-013**: Region membership MUST be by onset only, half-open [start, end), offered as a helper the tuple consumers
  call.
- **FR-014**: `mg_oracle_smf --tuples FILE.mid` MUST print canonical JSON (fixed key order, tuples sorted by track
  index, onset, pitch, duration, velocity; flags sorted), including the tempo map and meter map apart from the tuples.
- **FR-015**: A fixed-seed mutation run (seed 1037, 64 single-byte mutations per fixture) MUST read or refuse every mutated input with an
  offset inside the file and no crash; the seed and the mutation count are fixed in the test.
- **FR-016**: Each expectation MUST be hand-written before the code and stored in a committed expectations file; a
  planted wrong value per case family MUST make the check fail and name the field (the check prints the first
  differing expected line, which holds the field name).
- **FR-017**: The new CTest `oracle.smf_contract` MUST run the fixture, offset, tuple and mutation checks;
  `governance.oracle_independence` and `governance.r6_oracle_smf_parity` MUST keep passing.

### Acceptance-to-test map

| Acceptance | Scenarios | Test |
|---|---|---|
| R8F11-AC01 header/chunks | US1-1, US2-5 | `oracle.smf_contract` cases `ac01_*` (dump and check modes) |
| R8F11-AC02 velocity zero, missing off | US1-2..4, US3 T4-T6 | `oracle.smf_contract` cases `ac02_*`, `t4`..`t6` |
| R8F11-AC05 malformed VLQ, bounded refusal | US2-1..4, US2-6..7 | `oracle.smf_contract` cases `ac05_*`, `corrupt_*`, mutation run |
| Fold S-1 (H10 T1-T8) | US3 1-8 | `oracle.smf_contract` cases `t1`..`t8` |
| Fold S-6 (G09, G10a-c, G14, G17) | US3 9-12 | `oracle.smf_contract` cases `g09`, `g10a`..`g10c`, `g14_*`, `corrupt_*` |
| Track identity ruling | US3 13 | `oracle.smf_contract` cases `tid_*` |
| Parity and independence kept | US2-6 | `governance.r6_oracle_smf_parity` 23/23, `governance.oracle_independence` |

### Key Entities

- **Contract fixture**: a hand-typed hex listing, its `.mid` bytes, a pinned sha256 and an expected result.
- **Refusal**: reason text, byte offset, track index, status byte.
- **Note tuple**: track id, track index, program, pitch, onset@480, duration@480, velocity.
- **Flag**: `ppq_not_integral` (track, tick, division), `unclosed_note` (track, tick), `unmatched_off` (track, tick,
  key), `track_id_ambiguous` (track indexes).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of contract fixtures match their pinned digest and their hand-written expectation (R8F11-AC01,
  AC02).
- **SC-002**: 100% of malformed fixtures and all nine planted corrupt files are refused with the expected reason and
  offset (R8F11-AC05).
- **SC-003**: The H10 cases T1-T8 and the S-6 cases G09, G10a, G10b, G10c, G14 (both encodings) and G17 (nine files)
  give the hand-written results exactly.
- **SC-004**: The fixed-seed mutation run completes with 0 crashes and every input read or refused.
- **SC-005**: Every planted wrong expectation (at least one per case family) is rejected with the field named.
- **SC-006**: `governance.r6_oracle_smf_parity` 23/23 and `governance.oracle_independence` clean, unchanged.

## Assumptions

- Plan predecessors MG-1018 (resources tree) and MG-1023 (error convention) concern product code; the independent
  oracle may not use them, so this feature needs no code from them (divergence note: pre-built before they are
  recorded).
- The fixtures live under `tests/oracles/fileformat/contract/`; the G17 files stay at
  `tests/oracles/fileformat/planted/`.
- R8F11-AC03/AC06 (overlap and channel/control on the product side) belong to MG-1038; tempo/meter (AC04) to MG-1039.
- The S-6 research rulings on scoring (invalid output P = 0/|L|) are MG-1102's; this feature only flags.
- The pinned S6 and H10 sources are never edited; a correction arrives as a dated research note applied as an
  amendment.
