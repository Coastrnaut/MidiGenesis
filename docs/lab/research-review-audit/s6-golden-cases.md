# S-6: golden cases G01-G21 for the independent oracles

Status: research case specification, 2026-12-09, research/paper worktree. Research item S-6 of
`docs/lab/research-review-audit/rev10-round8-handoff.md` (section 7), from the design in
`docs/lab/research-review-audit/rev10-fidelity-and-oracles.md` section 3.2 (cited as "rev10"). Nothing was built, run
or registered. No product code was read. Definitions come from rev10 section 3.1 and
`rev14-new-study-protocol-draft.md` section 4.

Owner placements (relayed by the PM, 2026-12-09):
- Every case G01-G21 and the mutation log belong to **MG-1102**.
- The SMF-level cases **G09, G10, G14 and G17** are also byte fixtures for **MG-1037**.
- S-12 is option B. The export writes no chord symbols. Any check of locked chord symbols expects "not independently
  checked" and has no oracle value. No case below checks chord symbols.
- The chord-at-bar scope check is dropped. The closed list of scope checks is now: key and mode, pitch range, notes
  per bar, GM program, bar count.

## 0. Rules these cases fix

The cases depend on the following rules. Rules marked **(proposed)** fill a gap in rev10 or REV-14. They need a
yes at P04/P06; if a rule changes, the affected expected values change with it before S-7 pins the fixtures.

- **R-T1 Tuple.** A note tuple is (track id, program, pitch, onset, duration, velocity). Onset and duration are at
  480 PPQ. Velocity is the note-on velocity. Channel is not in the tuple.
- **R-T2 Track id (proposed).** The track id is the text of the track's first track-name meta event (FF 03). It is
  not the chunk index. rev10 G11 (tracks reordered, P = 1) needs this. The handoff S-1 item 1 says "track index",
  which would make G11 fail. The program is the track's first program change; a track with none has program "none".
- **R-T3 Track matching.** A locked track is matched in the output by (track id, program). A locked track with no
  match is missing: all its notes go to L \ O. Consequence: a program change on a locked track makes it missing
  (G12b). Scope checks find their track by track id only.
- **R-P1 Pairing.** A note-on with velocity 0 is a note-off. Same-pitch notes on one channel pair first-in, first-out.
  A note-on with no note-off ends at the track's end-of-track tick and sets flag `unclosed_note`; the note is still
  scored.
- **R-P2 PPQ.** Each event tick t at division d becomes t × 480 / d by integer arithmetic. Onset and off ticks are
  scaled separately; duration = scaled off - scaled onset. If t × 480 mod d is not 0, the file gets flag
  `ppq_not_integral` with track, tick and division. Nothing is rounded.
- **R-P3 Defect handling (proposed).** A file with `ppq_not_integral`, or a file that does not parse, is an invalid
  export. A missing output is scored the same way. For an invalid or missing output: O is empty, so P = 0/|L| and
  D_lock = |L|; round_trip_ok = false; E = E_max. (REV-14 fixes E here but not P or D_lock.)
- **R-R1 Region.** A note is in a lock range or scope range by its onset only, half-open [start, end).
- **R-M1 Multisets.** For each tuple x, let l(x) and o(x) be its counts in L and O.
  |L ∩ O| = Σ min(l, o); |L \ O| = Σ max(0, l - o); |O \ L| = Σ max(0, o - l).
  P = |L ∩ O| / |L|, reported as integers P_num / P_den, never reduced (8/12 is not 2/3).
  D_lock = |L \ O| + |O \ L|.
- **R-E1 Edit cost.** R_scope = 0 if every scope check passes, else N_scope. E = D_lock + R_scope.
  E_max = N_base + N_scope. Acceptable exactly when round_trip_ok and D_lock = 0 and every scope check passes
  (then E = 0).
- **R-L0 Empty lock set (proposed).** If |L| = 0, P is reported as "undefined (0/0)", never as 1. No case below has
  |L| = 0; the spec must still state it.
- **No collision.** A planted change must not turn a locked note into a tuple that already exists in L. Otherwise
  P is not (n-1)/n. Every planted change below was checked against the full L list.

## 1. Notation and the shared base song B0

Events are (track, tick, type, channel, key, velocity). Track is the chunk index in the file as written (0 =
first chunk). Ticks are absolute. Channels are 0-based. Types:
- `on`, `off`: note-on (0x9n) and note-off (0x8n); `off` velocity is the release velocity, ignored by the tuple.
- `prog`: program change; the key slot holds the program number, velocity "-".
- `name`: track-name meta FF 03; the key slot holds the text.
- `tempo`: FF 51; key slot = microseconds per quarter. `timesig`: FF 58. `keysig`: FF 59. `eot`: FF 2F.
At one tick, events are listed in file order. Format 1 unless stated. Plain encoding: a status byte on every
event, no running status, `off` as 0x8n with velocity 64.

**B0** (480 PPQ, 4 chunks):

```
T0 conductor: (0,0,name,-,"Conductor",-) (0,0,tempo,-,500000,-) (0,0,timesig,-,4/4,-) (0,3840,eot,-,-,-)
T1 Piano:     (1,0,name,-,"Piano",-) (1,0,prog,0,0,-)
              (1,0,on,0,60,100)    (1,960,off,0,60,64)
              (1,960,on,0,64,100)  (1,1920,off,0,64,64)
              (1,1920,on,0,67,100) (1,2880,off,0,67,64)
              (1,2880,on,0,72,100) (1,3840,off,0,72,64) (1,3840,eot,-,-,-)
T2 Strings:   (2,0,name,-,"Strings",-) (2,0,prog,2,48,-)
              (2,0,on,2,48,80) (2,0,on,2,55,80) (2,1920,off,2,48,64) (2,1920,off,2,55,64)
              (2,1920,on,2,53,80) (2,1920,on,2,57,80) (2,3840,off,2,53,64) (2,3840,off,2,57,64) (2,3840,eot,-,-,-)
T3 Bass:      (3,0,name,-,"Bass",-) (3,0,prog,1,33,-)
              (3,0,on,1,36,90)    (3,960,off,1,36,64)
              (3,960,on,1,43,90)  (3,1920,off,1,43,64)
              (3,1920,on,1,41,90) (3,2880,off,1,41,64)
              (3,2880,on,1,43,90) (3,3840,off,1,43,64) (3,3840,eot,-,-,-)
```

B0 tuples (track id, program, pitch, onset, duration, velocity):

| # | Tuple | # | Tuple | # | Tuple |
|---|---|---|---|---|---|
| p1 | (Piano, 0, 60, 0, 960, 100) | s1 | (Strings, 48, 48, 0, 1920, 80) | b1 | (Bass, 33, 36, 0, 960, 90) |
| p2 | (Piano, 0, 64, 960, 960, 100) | s2 | (Strings, 48, 55, 0, 1920, 80) | b2 | (Bass, 33, 43, 960, 960, 90) |
| p3 | (Piano, 0, 67, 1920, 960, 100) | s3 | (Strings, 48, 53, 1920, 1920, 80) | b3 | (Bass, 33, 41, 1920, 960, 90) |
| p4 | (Piano, 0, 72, 2880, 960, 100) | s4 | (Strings, 48, 57, 1920, 1920, 80) | b4 | (Bass, 33, 43, 2880, 960, 90) |

Durations: 960 - 0 = 960; 1920 - 960 = 960; 2880 - 1920 = 960; 3840 - 2880 = 960; 1920 - 0 = 1920; 3840 - 1920 = 1920.

N_base = 4 + 4 + 4 = 12.

**Lock set LK-A:** tracks Piano and Strings, all ticks. L = {p1..p4, s1..s4}, |L| = 8. All 8 tuples are distinct.

**Scope SC-A:** track Bass, ticks [0, 3840). N_scope = |{b1..b4}| = 4. E_max = 12 + 4 = 16.
Bar length at 4/4, 480 PPQ = 4 × 480 = 1920 ticks, so the scope is 3840 / 1920 = 2 bars.
Three scope checks, each by O5 counting on O1 tuples:
- SC1: GM program of track Bass = 34. On B0: 33 → fail.
- SC2: every Bass pitch in the scope is in [40, 52]. On B0: min 36 < 40 → fail.
- SC3: Bass notes per bar in the scope in [4.0, 8.0]. On B0: 4 notes / 2 bars = 2.0 → fail.
Each check fails on B0 (inclusion rule 4).

For G01-G07, G09, G10a, G11-G13 and G16 the output's Bass track equals B0's, so SC1-SC3 all fail, R_scope = 4, E = D_lock + 4 and the
output is not acceptable. round_trip_ok is true for every output that parses with no defect flag (the product
re-import is expected to equal the O1 tuples; O4 checks it).

## 2. Cases

Each case lists: purpose; input (output as a diff on B0 unless listed in full; lock and scope); expected; oracles;
Round 8 row. "Oracles" uses rev10's ids: O1 tuple reader, O2 lock oracle, O3 edit cost, O4 round trip, O5 scope
checks, O6 statistics. No G case tests O6; the O6 goldens are the McNemar cases (appendix).

### G01 — no change
- Purpose: identity; the R0 null output.
- Input: output = B0, byte-identical. LK-A, SC-A.
- Arithmetic: O = L. |L ∩ O| = 8. |L \ O| = 0, |O \ L| = 0. R_scope = 4.
- Expected: P = 8/8, D_lock = 0, SC1-SC3 fail, R_scope = 4, E = 0 + 4 = 4, round_trip_ok = true, acceptable = false.
- Oracles: O1, O2, O3, O4, O5. Row: MG-1102.

### G02 — one locked pitch +1
- Purpose: pitch is compared exactly.
- Input: B0 with p2's pitch 64 → 65: (1,960,on,0,65,100) and (1,1920,off,0,65,64). LK-A, SC-A.
- Arithmetic: new tuple (Piano, 0, 65, 960, 960, 100) is not in L (no Piano 65 in L). L \ O = {p2}: 1. O \ L =
  {new}: 1. |L ∩ O| = 8 - 1 = 7.
- Expected: P = 7/8, D_lock = 1 + 1 = 2, R_scope = 4, E = 6, acceptable = false.
- Oracles: O1, O2, O3. Row: MG-1102.

### G03 — one locked velocity +1
- Purpose: no tolerance on velocity.
- Input: B0 with p3's note-on velocity 100 → 101: (1,1920,on,0,67,101). LK-A, SC-A.
- Arithmetic: (Piano, 0, 67, 1920, 960, 101) not in L. L \ O = 1, O \ L = 1, |L ∩ O| = 7.
- Expected: P = 7/8, D_lock = 2, R_scope = 4, E = 6.
- Oracles: O1, O2, O3. Row: MG-1102.

### G04 — one locked onset +1 tick
- Purpose: onset is compared exactly; duration kept.
- Input: B0 with p1 moved one tick: (1,1,on,0,60,100) and (1,961,off,0,60,64) (the off moves too, so only the onset
  field changes). File order in T1 at ticks 960-961: (1,960,on,0,64,100) then (1,961,off,0,60,64). LK-A, SC-A.
- Arithmetic: tuple (Piano, 0, 60, 1, 961 - 1 = 960, 100); onset 1 ≠ 0, not in L. L \ O = 1, O \ L = 1, |L ∩ O| = 7.
- Expected: P = 7/8, D_lock = 2, R_scope = 4, E = 6.
- Oracles: O1, O2, O3. Row: MG-1102.

### G05 — one locked duration -1 tick
- Purpose: duration is compared exactly.
- Input: B0 with p3's off at 2879: (1,2879,off,0,67,64). LK-A, SC-A.
- Arithmetic: duration 2879 - 1920 = 959; (Piano, 0, 67, 1920, 959, 100) not in L. L \ O = 1, O \ L = 1,
  |L ∩ O| = 7.
- Expected: P = 7/8, D_lock = 2, R_scope = 4, E = 6.
- Oracles: O1, O2, O3. Row: MG-1102.

### G06 — one locked note deleted
- Purpose: deletion costs 1.
- Input: B0 without (1,2880,on,0,72,100) and (1,3840,off,0,72,64) (p4). LK-A, SC-A.
- Arithmetic: L \ O = {p4}: 1. O \ L = 0. |L ∩ O| = 7.
- Expected: P = 7/8, D_lock = 1, R_scope = 4, E = 5.
- Oracles: O1, O2, O3. Row: MG-1102.

### G07 — one note inserted in a locked range
- Purpose: P stays 1, so D_lock is needed beside P.
- Input: B0 plus (1,960,on,0,76,100) and (1,1440,off,0,76,64) on Piano. LK-A, SC-A.
- Arithmetic: O = L + {(Piano, 0, 76, 960, 480, 100)}. |L ∩ O| = 8. L \ O = 0. O \ L = 1.
- Expected: P = 8/8, D_lock = 1, R_scope = 4, E = 5.
- Oracles: O1, O2, O3. Row: MG-1102.

### G08 — duplicate locked note, one kept (corrected)
- Purpose: multiset, not set, semantics. rev10 gave only D_lock = 1; P = 1/2 is added here.
- Input base B8 (480 PPQ, 2 chunks):
  `(0,0,name,-,"Conductor",-) (0,0,tempo,-,500000,-) (0,0,timesig,-,4/4,-) (0,1920,eot,-,-,-)`;
  `(1,0,name,-,"Piano",-) (1,0,prog,0,0,-) (1,0,on,0,60,100) (1,0,on,0,60,100) (1,480,off,0,60,64)
  (1,480,off,0,60,64) (1,1920,eot,-,-,-)`.
  Output: B8 with one on and one off removed: `(1,0,on,0,60,100) (1,480,off,0,60,64)`.
  Lock: track Piano, all ticks. No scope (O2-only case; O3 fields not scored).
- Arithmetic: FIFO pairs on #1 with off #1 and on #2 with off #2; both give x = (Piano, 0, 60, 0, 480, 100). Any
  pairing gives the same, since both offs are at 480. l(x) = 2, o(x) = 1. |L ∩ O| = min(2, 1) = 1.
  |L \ O| = max(0, 2 - 1) = 1. |O \ L| = max(0, 1 - 2) = 0. |L| = 2.
- Expected: P = 1/2, D_lock = 1.
- Oracles: O1, O2. Row: MG-1102.

### G09 — same music at 960 PPQ
- Purpose: scale-down normalisation.
- Input: B0 with division 960 and every tick doubled (960 → 1920, 1920 → 3840, 2880 → 5760, 3840 → 7680). LK-A, SC-A.
- Arithmetic: t × 480 / 960 = t / 2; every tick is even, so remainder 0. 1920 → 960, 3840 → 1920, 5760 → 2880,
  7680 → 3840. Tuples equal B0's. No flag.
- Expected: P = 8/8, D_lock = 0, R_scope = 4, E = 4, no defect flag.
- Oracles: O1, O2. Rows: MG-1102, MG-1037 (byte fixture).

### G10 — PPQ that does not divide 480 (corrected)
rev10 used 96 PPQ, which cannot fail: 480 / 96 = 5, so t × 480 / 96 = 5t is always an integer. 384 is used instead.
At 384 PPQ, t × 480 / 384 = 5t / 4, an integer exactly when t mod 4 = 0.
- **G10a (clean 384).** Input: B0 with division 384 and every tick × 384/480 = × 4/5: 960 → 768, 1920 → 1536,
  2880 → 2304, 3840 → 3072. All are multiples of 4 (768 = 4 × 192, 1536 = 4 × 384, 2304 = 4 × 576, 3072 = 4 × 768).
  Back: 768 × 480 = 368640, / 384 = 960; 1536 → 737280 / 384 = 1920; 2304 → 1105920 / 384 = 2880;
  3072 → 1474560 / 384 = 3840. Expected: no flag, P = 8/8, D_lock = 0, R_scope = 4, E = 4.
- **G10b (one tick off).** Input: G10a with p4's on at 2305 instead of 2304: (1,2305,on,0,72,100); its off stays at
  3072. Arithmetic: 2305 × 480 = 1,106,400; 384 × 2881 = 1,106,304; remainder 96 ≠ 0 (2305 mod 4 = 1). The off:
  3072 × 480 = 1,474,560 = 384 × 3840, remainder 0. Expected: flag `ppq_not_integral` (track Piano, tick 2305,
  division 384), exactly one flag; by R-P3 invalid export: round_trip_ok = false, P = 0/8, D_lock = 8,
  E = E_max = 16, acceptable = false. No rounded tuple is produced.
- **G10c (odd tick at 960).** Input: G09 with p4's on at 5761 instead of 5760 (off at 7680). Arithmetic:
  5761 × 480 = 2,765,280; 960 × 2880 = 2,764,800; remainder 480 ≠ 0. Expected: one flag `ppq_not_integral`
  (Piano, 5761, 960); invalid export as G10b: P = 0/8, D_lock = 8, E = 16.
- Oracles: O1, O2, O3. Rows: MG-1102, MG-1037 (byte fixtures, all three).

### G11 — tracks reordered in the file
- Purpose: tracks match by id, not chunk index.
- Input: B0 with chunk order Conductor, Bass, Strings, Piano (same events, chunk index renumbered). LK-A, SC-A.
- Arithmetic: by R-T2/R-T3, Piano matches (Piano, 0) and Strings matches (Strings, 48). Tuples equal B0's.
- Expected: P = 8/8, D_lock = 0, R_scope = 4, E = 4.
- Oracles: O1, O2. Row: MG-1102.

### G12 — channel and program on a locked track
- **G12a (channel).** Input: every Piano channel event moved from channel 0 to 5, program 0 kept. Arithmetic:
  channel not in the tuple, so tuples equal B0's. Expected: P = 8/8, D_lock = 0, E = 4.
- **G12b (program, consequence of R-T3).** Input: Piano's program change 0 → 1: (1,0,prog,0,1,-). Arithmetic: no
  output track matches (Piano, 0), so p1..p4 go to L \ O: 4. The (Piano, 1) notes are not in a locked track of the
  output: O \ L = 0. |L ∩ O| = 8 - 4 = 4. Expected: P = 4/8, D_lock = 4, R_scope = 4, E = 8. If P04/P06 drops the
  program from track matching, the expected values become P = 8/8, D_lock = 0, E = 4.
- Oracles: O1, O2, O3. Row: MG-1102.

### G13 — tempo map changed, ticks unchanged
- Purpose: tempo is reported apart, not in P.
- Input: T0 tempo at 0 changed to 600000 and a second tempo (0,1920,tempo,-,400000,-) added. Notes unchanged.
  LK-A, SC-A.
- Expected: P = 8/8, D_lock = 0, R_scope = 4, E = 4; tempo map reported as changed (2 entries vs 1).
- Oracles: O1, O2. Row: MG-1102.

### G14 — running status, velocity-0 offs, overlapping same pitch
- Purpose: two encodings give the same tuples; FIFO pairing.
- Input base B14 (480 PPQ, 2 chunks, T0 as B8 with eot at 1920). T1 plain encoding:
  `(1,0,name,-,"Piano",-) (1,0,prog,0,0,-) (1,0,on,0,64,100) (1,100,on,0,64,90) (1,200,off,0,64,64)
  (1,300,off,0,64,64) (1,480,on,0,67,100) (1,960,off,0,67,64) (1,1920,eot,-,-,-)`.
  T1 bytes (delta, event):
  `00 FF 03 05 50 69 61 6E 6F | 00 C0 00 | 00 90 40 64 | 64 90 40 5A | 64 80 40 40 | 64 80 40 40 |
  81 34 90 43 64 | 83 60 80 43 40 | 87 40 FF 2F 00`.
  Output: same notes with running status and 0x90 velocity-0 offs:
  `00 FF 03 05 50 69 61 6E 6F | 00 C0 00 | 00 90 40 64 | 64 40 5A | 64 40 00 | 64 40 00 | 81 34 43 64 |
  83 60 43 00 | 87 40 FF 2F 00`.
  Deltas: 100 = 0x64; 480 - 300 = 180 = 1 × 128 + 52 → 81 34; 960 - 480 = 480 = 3 × 128 + 96 → 83 60;
  1920 - 960 = 960 = 7 × 128 + 64 → 87 40. 0x40 = 64, 0x43 = 67, 0x5A = 90, 0x64 = 100.
  Lock: track Piano, all ticks. No scope (O1/O2 case).
- Arithmetic (FIFO per channel and pitch): on@0 (v100) pairs with off@200 → (Piano, 0, 64, 0, 200, 100); on@100 (v90)
  pairs with off@300 → (Piano, 0, 64, 100, 200, 90); (Piano, 0, 67, 480, 480, 100). Both files give these three.
  (LIFO would give (64, 0, 300, 100) and (64, 100, 100, 90); the different velocities make the two rules visible.)
- Expected: identical tuple lists for both files; P = 3/3, D_lock = 0.
- Oracles: O1, O2, O4. Rows: MG-1102, MG-1037 (byte fixtures).

### G15 — note crossing a region lock boundary
- Purpose: region membership by onset only, half-open.
- Input: lock set LK-R = region [960, 3840) on all tracks (no track lock). No scope (O2-only case; LK-R overlaps
  the Bass scope). Output: B0 with s1's pitch 48 → 50: (2,0,on,2,50,80) and (2,1920,off,2,50,64).
- Arithmetic: base onsets in [960, 3840): p2 (960), p3 (1920), p4 (2880), s3 (1920), s4 (1920), b2 (960), b3 (1920),
  b4 (2880) → |L| = 8. s1 and s2 start at 0 < 960 and end at 1920 inside the region: out by R-R1. The changed note
  starts at 0: not in O. O = the same 8 tuples.
- Expected: P = 8/8, D_lock = 0. (An overlap rule would wrongly put s1, s2 in L: |L| = 10, P = 9/10, D_lock = 2.)
- Oracles: O1, O2. Row: MG-1102.

### G16 — locked track missing in the output
- Input: B0 without the Strings chunk (3 chunks; header track count 3). LK-A, SC-A.
- Arithmetic: L \ O = {s1..s4}: 4. O \ L = 0. |L ∩ O| = 4.
- Expected: P = 4/8 (not 1/2), D_lock = 4, R_scope = 4, E = 8.
- Oracles: O1, O2, O3. Row: MG-1102.

### G17 — corrupt output
- Input: each of the nine files `tests/oracles/fileformat/planted/corrupt_*.mid` as the output, LK-A, SC-A.
  sha256 at this worktree's HEAD (55b47fcd7):
  - corrupt_bad_magic.mid 70b93bc458aca87004646fc2d6c5019486bb2588c262bb620569d8e1d6c43b50
  - corrupt_data_after_eot.mid 99beacb199f6dde232a8aa9a6255c8b8ad65ebfd1d921864d60638ed2595e79b
  - corrupt_five_byte_vlq.mid d6c29b92aea2b9eac97eef463a2f62e8f434e94150917f07454e9b09f9e000c6
  - corrupt_missing_data_byte.mid 6e38117912a6d5514fc957279954bcca4183035c61dccc7d955d15eb1c3cb645
  - corrupt_no_end_of_track.mid ac70fe5be1711c893a7fe1cff70ffc878a855aa089fd3442fb07637812423937
  - corrupt_no_running_status.mid b377f7584198b37ea375d4fb9abec710df3c0383ac31ab1090a416a63f05a505
  - corrupt_smpte.mid c445fbc4956917e150e473687f19108669ecfbc5824a493145fad22f16637991
  - corrupt_track_count.mid 776265e634c1a4d5d462eb1fb81ddd2d0915577109b949b5e5fb187f9bf8fa08
  - corrupt_truncated_chunk.mid e831d2842d4eebe7252239ee09f4c443a88f73fed3a85d97ef2f5f726961fbda
- Arithmetic (R-P3): O empty. |L ∩ O| = 0; L \ O = 8; O \ L = 0.
- Expected for each file: parse fails with its current reason; round_trip_ok = false; P = 0/8, D_lock = 8,
  E = E_max = 12 + 4 = 16, acceptable = false.
- Oracles: O1, O3, O4. Rows: MG-1102, MG-1037 (byte fixtures).

### G18 — scope rewritten to pass; locks intact
- Input: B0 with the Bass chunk replaced:
  `(3,0,name,-,"Bass",-) (3,0,prog,1,34,-)` then eight notes on channel 1, velocity 90, pitches 40, 43, 45, 47, 48,
  47, 45, 43 at onsets 0, 480, 960, 1440, 1920, 2400, 2880, 3360, each off 480 ticks later, `(3,3840,eot,-,-,-)`.
  LK-A, SC-A.
- Arithmetic: Piano and Strings unchanged: P = 8/8, D_lock = 0. SC1: program 34 = 34 → pass. SC2: min 40 ≥ 40,
  max 48 ≤ 52 → pass. SC3: 8 notes in [0, 3840) / 2 bars = 4.0, in [4.0, 8.0] → pass. R_scope = 0.
- Expected: E = 0 + 0 = 0, round_trip_ok = true, acceptable = true.
- Oracles: O1, O2, O3, O4, O5. Row: MG-1102.
- **G18b:** G18 plus G02's change (p2 pitch 65). P = 7/8, D_lock = 2, R_scope = 0, E = 2, acceptable = false.

### G19 — locks intact, one scope check fails
- Input: G18 with the Bass program left at 33: (3,0,prog,1,33,-). LK-A, SC-A.
- Arithmetic: SC1: 33 ≠ 34 → fail. SC2 pass, SC3 pass (as G18). One fail → R_scope = N_scope = 4.
- Expected: P = 8/8, D_lock = 0, SC1 fail / SC2 pass / SC3 pass, E = 0 + 4 = 4, acceptable = false.
- Oracles: O3, O5. Row: MG-1102.

### G20 — no output
- Input: no output file. LK-A, SC-A.
- Arithmetic (R-P3): O empty; L \ O = 8.
- Expected: P = 0/8, D_lock = 8, round_trip_ok = false, E = E_max = 12 + 4 = 16, acceptable = false.
- Oracles: O3. Row: MG-1102.

### G21 — key scope check
- Purpose: O5 key and mode by notes only. Each passage: 480 PPQ, one track "Piano", program 0, channel 0,
  velocity 100, 16 quarter notes (onset 480 × i, i = 0..15, duration 480), 4 bars.
- **G21a.** Pitches by bar: 60 64 67 72 | 65 69 72 69 | 67 71 74 71 | 60 64 67 72. Pitch-class counts (C..B):
  C 5, D 1, E 2, F 1, G 3, A 2, B 2, others 0 (sum 16). Expected: C major.
- **G21b.** Pitches: 57 60 64 69 | 62 65 69 65 | 64 68 71 68 | 57 60 64 69. Counts: A 5, C 2, D 1, E 3, F 2, G# 2,
  B 1 (sum 16). Expected: A minor.
- **G21c (metadata trap).** G21a with (0,0,keysig,-,"2 sharps major",-) (FF 59 02 02 00, D major) in T0.
  Expected: C major (the key signature is ignored).
- **G21d (published example).** Filled at R7 once the O5 profile source is chosen (handoff S-4 item 1): the
  source's worked example, with its published label quoted as the expected value.
- Cross-check (computation aid, not the oracle method): Pearson correlation of the counts with the Krumhansl-Kessler
  and Temperley profiles as typed in `scripts/experiments/theory_reference/theory_reference.py:34-37`. G21a: KK top
  C major r = 0.930, next A minor 0.691; Temperley C major 0.884, next G major 0.600. G21b: KK A minor 0.903, next
  A major 0.636; Temperley A minor 0.884, next F major 0.552. Both labels are clear under both profiles. The third
  O5 method must give the same labels; if it does not, that is a finding, not a label change.
- Oracles: O5 (O1 for the tuples). Row: MG-1102 (with MG-1049 for the key method).

## 3. Planted-wrong-value log (mutation log)

Each run feeds one wrong value as the expected value (or as the product's reported value). Both the oracle parity
check and the product parity check must reject it and name the field.

| Case | Field | Right | Planted wrong | Error it models |
|---|---|---|---|---|
| G01 | D_lock | 0 | 1 | off-by-one |
| G02 | D_lock | 2 | 1 | a changed note counted as one edit |
| G03 | P_num | 7 | 8 | velocity tolerance |
| G04 | P_num | 7 | 8 | onset tolerance of 1 tick |
| G05 | D_lock | 2 | 0 | duration ignored |
| G06 | D_lock | 1 | 2 | deletion counted as change |
| G07 | P_num/P_den | 8/8 | 8/9 | output size used as denominator |
| G08 | P_num/P_den | 1/2 | 1/1 | set instead of multiset |
| G09 | P_num | 8 | 0 | no PPQ normalisation |
| G10a | flag | none | `ppq_not_integral` | false flag on t mod 4 = 0 |
| G10b | onset of p4 | no tuple, flag | 2881 (rounded) | rounding instead of flag |
| G10c | E | 16 | 4 | defect ignored |
| G11 | P_num | 8 | 4 | matching by chunk index |
| G12a | P_num | 8 | 4 | channel in the tuple |
| G12b | D_lock | 4 | 0 | program ignored in matching |
| G13 | D_lock | 0 | 16 | ticks converted to time with the tempo map |
| G14 | tuple | (64, 100, 200, 90) | (64, 100, 100, 90) | LIFO pairing |
| G15 | P_den | 8 | 10 | membership by overlap |
| G16 | P_num/P_den | 4/8 | 1/2 | fraction reduced |
| G17 | E | 16 | 4 | corrupt file scored as R0 |
| G18 | acceptable | true | false | scope check inverted |
| G18b | E | 2 | 6 | R_scope added while scope passes |
| G19 | E | 4 | 1 | R_scope as the count of failed checks |
| G20 | E | 16 | 12 | E_max without N_scope |
| G21a | key | C major | A minor | relative minor confusion |
| G21c | key | C major | D major | key signature read |

## 4. Check of the other values in rev10 and the handoff

Every value was recomputed by hand from the definitions.
- rev10 section 3.2: apart from G08 (P missing) and G10 (96 PPQ), no expected value is wrong. G02-G07, G09, G11-G20
  hold. Three rules are missing and change values: the track id (R-T2; with a chunk index G11 fails), the effect of
  a program change on a locked track (G12b), and P and D_lock for invalid or missing output (R-P3). rev10 G21 relies
  on a "published profile" example, but no third profile is verified yet (handoff S-4).
- Handoff S-2 table: all values hold (G16 4/8 with two 4-note tracks; G19 E = 10; G17/G20 E = 40 + 10 = 50;
  G02 + G18 E = 2). This file uses a smaller base (N_base = 12, N_scope = 4) so every note can be listed; its
  values replace the S-2 table for S-7.
- Handoff S-1 T1-T8: hold. T3: 1 × 480 = 480, 480 mod 384 = 96 ≠ 0. T4: FIFO gives (64, 0, 200) and (64, 100, 200).
  But S-1 item 1 puts the track index in the tuple; this conflicts with G11 (see R-T2).
- Handoff S-10: N3 values hold (20 - k over 20; D_lock = 2k: 2, 4, 10), provided no planted +1 pitch collides with
  another locked tuple. N1: E = 0 + 12 = 12 holds.

## Appendix. O6 McNemar cases (handoff S-5), checked

- b = 8, c = 1, n = 9: P(X ≤ 1) = (C(9,0) + C(9,1)) / 2^9 = (1 + 9) / 512 = 10/512. Two-sided = 20/512 = 0.0390625.
  Greater: P(X ≥ 8) = (9 + 1) / 512 = 0.01953125.
- b = 6, c = 0: two-sided = 2 × 1/64 = 0.03125.
- b = 5, c = 5, n = 10: P(X ≤ 5) = (1 + 10 + 45 + 120 + 210 + 252) / 1024 = 638/1024; × 2 > 1, capped at 1.
All four hold. They belong to MG-1047, not to G01-G21.

## Research rulings on the four rule gaps (2026-12-09, provisional until confirmed at P04/P06)

1. **Track id.** The track id is the track-name meta text. A track with no name, or two tracks with the same name, is
   flagged `track_id_ambiguous`, and the file is scored as invalid output (rule 3). G11 (tracks reordered) therefore
   keeps P = 1.
2. **Program change on a locked track.** Tracks are matched by name (rule 1), so a program change does not by itself
   make a track missing. A changed program on a locked track is a lock violation. It is flagged
   `locked_program_changed`, and every note of that track counts as not preserved. G12b's values (P = 4/8,
   D_lock = 4) stand.
3. **Invalid or missing output.** O is empty: P = 0/|L|, D_lock = |L| and E = E_max. G10b, G10c, G17 and G20 use this.
4. **Empty lock set.** P is reported as 0/0, meaning not defined, and never as 1. Analyses exclude such units from P
   and report the count.

## Added cases for the rulings (from s9-s11-protocol-clauses.md, S11-19 and S11-22)

- **G11b:** the base song with the Piano track's name meta event removed. Expect flag `track_id_ambiguous`, scored as
  invalid output: P = 0/8, D_lock = 8, E = 16 (E_max). Planted wrong value: P = 8/8.
- **G11c:** the base song with the Strings track renamed "Piano", giving a duplicate name. Expect the same flag and
  values as G11b. Planted wrong value: D_lock = 0.
- **G22:** a song with no locked notes (|L| = 0) and the Bass scope unchanged from G01's edit. Expect P = 0/0 (not
  defined, excluded from P and counted), D_lock = 0, and E = R_scope, equal to the R_scope value computed for G01's edit (E = 4 is the clauses file's proposal; confirm against G01 before pinning). Planted wrong value:
  P = 1.
All three belong to MG-1102.
