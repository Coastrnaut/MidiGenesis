# RP-216 deviation note 001 (2026-12-10, before any case ran)

Protocol: `rp216-context-aware-regeneration.md`, fixed at b1e5f72cf. Review answered: `review-rp213-217.md` (findings
216-1..216-7).

Written 2026-12-10 ~21:25 EST by a research writer agent, outcome blind: no run folder, cells file, MidiGenesis-out
content, lane log, rulings file or holdout path was read; no planted case or pair of RP-216 has run. The protocol file
is not edited. This note is its dated deviation note 001; every rule below holds from the first planted case on, and
the binding note (section 7) must agree with it.

Checked for this note: the SECTION and TRACK lines of the four album fixtures (bar positions below).

## D1. Distance limit for the join notes (216-1, major): fixed, with the expected count stated as a minimum

- **P1**: the before note must start at or after (region start tick - one bar). Otherwise P1 is "not applicable" for
  the pair (counted).
- **P2**: the after note must start before (region end tick + one bar), where the region end tick is the start of the
  bar after the region's last bar. Otherwise P2 is "not applicable" for the pair (counted).
- S2 keeps its own rule (4 bars before and 4 after); P3, D_lock, S1 and S3 are unchanged.

From the fixtures' SECTIONS and MUTE lines, 5 regions give a join across 8 or more silent bars on the harmony track:

| Fixture | Track | Region | Silent span | Measure not applicable |
|---|---|---|---|---|
| F2 | KEYS | (b) 17-20 | muted in B1 (bars 21-28); next note bar 29 | P2 |
| F3 | CHORDS | (b) 21-24 | absent from BUILD1 (bars 25-32); next note bar 33 | P2 |
| F4 | KEYS | (b) 17-20 | muted in CHORUS1 (bars 21-28); next note bar 29 | P2 |
| F2 | KEYS | (c) 29-30 | muted in B1 (bars 21-28); last note before in bar 20 | P1 |
| F4 | KEYS | (c) 29-30 | muted in CHORUS1 (bars 21-28); last note before in bar 20 | P1 |

So at least 5 regions x 5 seeds = 25 pairs per arm have one join measure not applicable (15 for P2, 10 for P1). The join
notes lie outside the region, in the base song, so the count is the same in both arms. The 25 is a minimum, not an
exact expectation: a note held longer than one bar (for example a bass pedal) can make further pairs not applicable.
Every such pair is counted and listed; none is dropped from the pair table.

## D2. Arm settings (216-2, major): fixed

- Both arms run on the same copied binary (one sha256).
- **Arm A**: region regeneration with every MG-1061/1062 context input off.
- **Arm B**: the same command with all three context inputs on (neighbouring notes, motif, other-role onsets), each at
  its default.
- The binding note names the exact option or field for each input and its on and off values, before the first pair.
  If the landed binary lacks any of the three inputs or offers no way to switch it off, the run waits; the alternative
  is a dated deviation note before the first pair that names the missing input and states that arm B is reduced.

## D3. Reading rule (216-3, major): fixed

Written before any pair, used verbatim in the write-up:

1. Any pair with D_lock > 0 in arm B is reported first, with its count, before any join result.
2. "B is described as smoother only if the median paired difference favours B on both P1 and P2, and B-better exceeds
   B-worse on both; otherwise the result is described as mixed or no difference."
3. P3 is reported beside it with its own sentence: "B places more join notes on chord tones" only if the median paired
   difference favours B on P3 and B-better exceeds B-worse on P3; otherwise "mixed or no difference".
4. Results by track and by region type are descriptive only and never change the sentences of 2 and 3.

## D4. Pairs in the medians, and the Identical column (216-4, major): fixed

- The medians and counts of P1-P3 and S1-S2 use every pair complete in both arms, lock violations included (each
  measure excludes only its own "not applicable" pairs).
- A second line per measure excludes the pairs with D_lock > 0 in either arm.
- Pairs failed in A, in B or in both enter no median; they appear only in the failure-class table.
- The measure table gains an **Identical** column (pairs whose two arm outputs are identical); identical pairs are
  also counted in "Equal" by value but are shown apart and never read as favouring either arm.

## D5. S3 (216-5, minor): fixed

S3 stays secondary. The binding note names the MG-1061 diagnostic field used for S3 and its direction (which value is
better) before the first pair; without both, S3 is reported "not defined" and has no row values.

## D6. D_lock counting (216-6, minor): fixed

D_lock covers every note outside the region or on a locked track, compared as (track, pitch, onset, duration,
velocity) between the base song and the arm's output. Let n_missing = notes in the base song not in the output and
n_extra = notes in the output not in the base song. **D_lock = the larger of n_missing and n_extra.** So an added note
counts 1, a deleted note counts 1, and a changed or moved note (one missing plus one extra) counts 1, which keeps the
planted broken case of section 5 (one locked note moved one tick) at D_lock = 1. The report also lists n_missing and
n_extra.

## D7. S1 name (216-7, minor): fixed

S1 is renamed "notes ending at the region end": the count of notes inside the region whose end tick equals the region
end tick. The report makes no claim that such a note was cut by the product.

## Disposition table

| Finding | Severity | Disposition |
|---|---|---|
| 216-1 | major | fixed (D1: 1-bar limit; 25 pairs per arm as a minimum, not the exact count the review gave) |
| 216-2 | major | fixed (D2) |
| 216-3 | major | fixed (D3) |
| 216-4 | major | fixed (D4) |
| 216-5 | minor | fixed (D5) |
| 216-6 | minor | fixed (D6) |
| 216-7 | minor | fixed (D7) |

Counts: 7 findings; fixed 7, deferred 0, rejected 0.
