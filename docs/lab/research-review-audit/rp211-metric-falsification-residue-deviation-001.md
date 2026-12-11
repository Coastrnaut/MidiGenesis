# RP-211 deviation 001: red-team fixes, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any fixture of §5 was written, hashed or scored
and before any `studio analyze` call on any RP-211 fixture. Doc-only research record.

- Applies to: `rp211-metric-falsification-residue.md` at commit c37055734, blob sha256
  1f355e5df3a2acdbb57972bc10dcf2993b4ff2a07755060a1f3eb582613fece7 (unchanged at the time of writing).
- Findings from: `after-t6/review-rp208-222.md` (non-writer review) at commit 06d7ba7b4, blob sha256
  62b56bb57a5c0032edf1fd980910ae2166b31dfba363fefee313cd2e1acfcd76, §3 (211-1..211-5).
- Precedence: the record's "Amendments: None" is read as pointing to this note. Where this note and the record differ,
  this note governs. The record is not edited. A later change is deviation 002, dated, committed before the case it
  governs.
- Outcome-blind: the author did not open rulings-2026-12-10.md, any cells file, MidiGenesis-out, any lane log, any run
  folder or output, or any E04, E41 or E64 result, and opened, listed or searched no held-out path. Card definitions
  were read from `rev12-metric-validity.md` §8.2 only (chord_tone_ratio, interval_entropy). Nothing was built, run or
  sent. 0 USD. The C07 entropy below was hand-computed and checked with a three-line `python -I` sum on the listed
  intervals; no repository code was imported.

## 1. Fixes

### 211-1 (major): fixtures hashed before any studio analyze run

Replaces the fixture timing of §4 and §5 (task T007):

1. All 38 fixture files (C01..C19, A and B) are written and their sha256 values, together with the exact hand count of
   every case (211-2), are committed in one commit before any `studio` command touches any of them. That commit's sha
   goes in the §6 header.
2. Validation (rc 0) runs only after that commit. A fixture refused at validation is fixed in a dated line that keeps
   the refusal message, the old sha256 and the new sha256; the new file is committed before any `studio analyze` call
   on it.
3. Every `studio analyze` call is logged with its time (EST), fixture path, fixture sha256 and output sha256. The log
   is kept under the gitignored `out/` tree; only its path and sha256 are committed.
4. A fixture changed after any analyze output exists for it is a dated deviation that keeps the first result: the
   first result is reported in §6 and decides the verdict; the result on the changed fixture is reported beside it.

### 211-2 (major): the hand counts are used in the verdict

Adds a fixed column to the §6 results table: "agrees with hand count within 0.01 (yes / no)", comparing the binary's A
and B values with the committed hand counts (both A and B must be within 0.01 for "yes").

- Every case's hand count is an exact number (or exact fraction) in the 211-1 commit. Cases written in the record as
  "> 0", "close to 1" or "hand count in fixture notes" (C06, C07, C08, C12, C13, C17) get their exact numbers there.
- A "no" is reported beside the verdict and handed to engineering with the case, both values, both hand counts and the
  fixture hashes. It is never re-explained into a "yes" and never changes the fixture or the hand count.
- The §4 verdict rule (B - A > 1e-9 holds) is unchanged; the §7 counts are reported twice: as the record defines them,
  and "holds and agrees" (holds on this case and "yes" in the new column).

### 211-3 (minor): exact lists for C01 and C07

Shared conventions of §3 apply (4/4, 120 bpm, C major, 480 ticks per quarter, chord map in the MGL plan; velocity 80
on every note). Interval size is unsigned, as the card defines it: min(12, |interval|).

**C01 (harmony.chord_tone_ratio).** The melody is 16 half notes (duration 960 ticks), two per bar, starting on beats
1 and 3, so every melody note starts on a beat and the on-beat count is exactly 16; there are no off-beat notes. This
replaces "melody quarters" in the record. Chords: C in bars 1-2, F in bars 3-4, G in bars 5-6, C in bars 7-8. In each
bar the first note is a chord tone and the second a non-chord tone; B moves each second note to the chord tone one
semitone away (the nearest; no ties).

| Bar | Chord | Note 1 (tick, pitch; A and B) | Note 2 (tick, pitch A → B) |
|---|---|---|---|
| 1 | C | 0, 67 | 960, 65 → 64 |
| 2 | C | 1920, 72 | 2880, 65 → 64 |
| 3 | F | 3840, 69 | 4800, 64 → 65 |
| 4 | F | 5760, 72 | 6720, 64 → 65 |
| 5 | G | 7680, 71 | 8640, 72 → 71 |
| 6 | G | 9600, 74 | 10560, 72 → 71 |
| 7 | C | 11520, 64 | 12480, 65 → 64 |
| 8 | C | 13440, 60 | 14400, 65 → 64 |

Hand count: A 8/16 = 0.50, B 16/16 = 1.00 (unchanged from the record).

**C07 (melody.interval_entropy).** All notes are quarter notes (480 ticks), one melody track.

- A: 25 notes alternating 60, 62, 60, 62, ..., ending on 60: 24 intervals, signed +2 and -2 in turn, all of size 2.
  Hand count: entropy 0, normalised 0.000000.
- B: 25 notes starting on 66, with the 24 signed intervals, in order, +0, -0, +1, -1, +2, -2, +3, -3, +4, -4, +5, -5,
  +6, -6, +7, -7, +8, -8, +9, -9, +10, -10, +11, -12. Pitches stay between 65 and 77; the last note is 65. Sizes 0 to
  10 occur twice each (22 intervals) and sizes 11 and 12 once each (2 intervals). Hand count: H = (11 x (2/24) x
  log2(12) + 2 x (1/24) x log2(24)) / log2(13) = 0.991313.
- Size-0 intervals (repeated notes) are in B on purpose and count under the card as written. If the metric drops
  repeated notes, its B value differs from the hand count and the 211-2 column reads "no"; that is reported, not
  re-explained.

### 211-4 (minor): flags that differ at T6

If the released catalog's `studio analyze` flags differ from `--all --mgl <fixture> --seeds 1 --json`, the documented
equivalent is written in a dated line (old flags, new flags, catalog path and sha256) before any fixture is scored.
That line is the command for every fixture; it is not changed after any output exists.

### 211-5 (minor): a stability row for declared-unchanged metrics

For every case whose "side effects" column names a metric as unchanged (C02: contour and melody.stepwise_ratio; C03:
none intended; C14: arrangement.section_contrast), and for every residue metric the case does not touch by
construction, §6 gets a descriptive stability row: the metric, its A and B values and B - A. No verdict is given on
these rows, they do not enter the §7 counts, and they are not a quality claim.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| 211-1 | major | fixed | §1, 211-1: fixtures and hand counts hashed and committed before any studio command; analyze log; first result kept |
| 211-2 | major | fixed | §1, 211-2: "agrees with hand count within 0.01" column, used beside the verdict, never re-explained |
| 211-3 | minor | fixed | §1, 211-3: exact C01 and C07 lists; interval size unsigned |
| 211-4 | minor | fixed | §1, 211-4 |
| 211-5 | minor | fixed | §1, 211-5: descriptive stability rows, no verdict |

Counts: 5 findings (2 major, 3 minor); 5 fixed; 0 deferred; 0 rejected.
