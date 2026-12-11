# RP-211 deviation 002: check fix, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any fixture of §5 was written, hashed or scored
and before any `studio analyze` call on any RP-211 fixture. Doc-only research record.

- Applies to: `rp211-metric-falsification-residue.md` at commit c37055734 (blob sha256
  1f355e5df3a2acdbb57972bc10dcf2993b4ff2a07755060a1f3eb582613fece7) and its deviation 001 (commit 848405f37, blob
  sha256 2b65314527fb32aaa05b35385198e3da886e0458acef6e53351942430c9d42ff).
- Findings from: `after-t6/check-rp208-222-deviations.md` (non-writer check, commit 90689f6ae, blob sha256
  c3d67b8504c1280277ee806b78f7d8aad9788b5185ed39975f1630e22bbe28f9), §3 and §4 (K-5).
- Precedence: where this note differs from deviation 001 or the record, this note governs. Neither is edited.
- Written by a research writer agent who wrote neither the record, deviation 001 nor the check. Outcome-blind: no
  rulings file, cells file, MidiGenesis-out content, lane log, run folder or output, or E04, E41 or E64 result was
  opened, and no held-out path was opened, listed or searched. Nothing was built, run or sent. 0 USD. Read for this
  note: `src/analysis/analysis.cpp`, the `harmony.chord_tone_ratio` block (it pools the on-beat notes of every pitched
  track, and reads chords from the plan's chord map).

## 1. Fixes

### K-5 (minor): C01 has the melody as its only pitched track

Added to deviation 001's 211-3 (C01).

- `harmony.chord_tone_ratio` counts the on-beat notes of **every pitched track**, and takes the chords from the plan's
  chord map, not from a chord track. A realised chord or bass track would add notes to the count and make the hand
  count (A 8/16, B 16/16) wrong.
- So C01 A and C01 B each contain exactly one track with notes: the melody of deviation 001. The chord map stays in the
  MGL plan as chord events only. No chord, bass, pad or other pitched track is written or realised, and no drum track is
  written either (it is not needed).
- After validation (rc 0) and before any `studio analyze` call on C01, the realised track count is checked with an
  independent read (`studio smf dump` of the compiled song, or the compile's own track list). If any pitched track other
  than the melody is present, C01 is fixed by a dated line under deviation 001's 211-1 step 2 (refusal reason, old and
  new sha256), and the new file is committed before any analyze call on it.
- This rule is stated in the 211-1 fixture commit beside C01's hand count.

## 2. Deadlines

| Item | Deadline |
|---|---|
| K-5 single pitched track rule | in the 211-1 fixture commit, before any studio call on any fixture |
| Track count check on C01 | after validation, before any `studio analyze` call on C01 |

## 3. Disposition table

| Check item | Severity | Disposition | Where fixed |
|---|---|---|---|
| K-5 | minor | fixed: C01 has the melody as its only pitched track; checked before any analyze call | §1, K-5 |

Counts: 1 item; 1 fixed; 0 deferred; 0 rejected. The check found no other item for RP-211.
