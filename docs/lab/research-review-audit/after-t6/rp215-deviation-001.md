# RP-215 deviation note 001 (2026-12-10, before any case ran)

Protocol: `rp215-declared-realised-structure.md` with `rp215-scope.tsv`, fixed at b1e5f72cf. Review answered:
`review-rp213-217.md` (findings 215-1..215-6).

Written 2026-12-10 ~21:15 EST by a research writer agent, outcome blind: no run folder, cells file, MidiGenesis-out
content, lane log, rulings file or holdout path was read; no planted case, scope row or comparison of RP-215 has run.
Neither the protocol nor the scope file is edited. This note is their dated deviation note 001; every rule below holds
from the first planted case on.

## D1. Window rule wording (215-2, minor): fixed

Section 4's "consecutive boundary bars inside a 2-bar window keep the first" now reads: **a boundary 1 bar after a kept
boundary is dropped** (boundaries 2 or more bars apart are both kept). Rules are applied in bar order. This changes no
expected value of T-pass or T-fail: their realised boundaries (T-pass 5, 13, 25; T-fail 5, 17, 25) are never 1 bar
apart.

## D2. Third planted case T-fill (215-1, major): fixed

Added before any scope row. Declared form as in section 6 (boundaries 5, 13, 25). T-fill = T-pass except bar 8:

| Bars | onsets per bar | vel | tracks |
|---|---|---|---|
| 1-4 | 8 | 50 | PAD |
| 5-7 | 16 | 64 | PAD, BASS |
| 8 | 24 | 64 | PAD, BASS |
| 9-12 | 16 | 64 | PAD, BASS |
| 13-24 | 32 | 80 | PAD, BASS, DRUMS |
| 25-30 | 40 | 96 | PAD, BASS, DRUMS, ARP |

Working:

- bar 5: track set changes -> boundary. Bar 8: 24 vs 16, difference 8 >= 30% of 24 = 7.2 -> boundary. Bar 9: 16 vs 24,
  difference 8 >= 7.2, but 1 bar after the kept boundary 8 -> dropped (D1). Bar 13 and bar 25: track set changes ->
  boundaries. Realised boundaries 5, 8, 13, 25; segments 1-4, 5-7, 8-12, 13-24, 25-30 (5 segments).
- VERSE energy (bars 5-12): onsets 7 x 16 + 24 = 136, 17 per bar; every note-on at velocity 64; 17 x 64 / 127 = 8.57.
  INTRO 8 x 50 / 127 = 3.15; CHORUS 32 x 80 / 127 = 20.16; OUTRO 40 x 96 / 127 = 30.24.

Expected values:

| Case | M1 | M2 | M3 | M4 |
|---|---|---|---|---|
| T-fill | fail (5 segments vs 4 sections) | pass (hits at 5, 13, 25; lengths 4, 8, 12, 6) | 3/3 = 1.00 pass | rho = 1.0 pass (3.15, 8.57, 20.16, 30.24) |

The void rule of section 6 now covers all three cases: if T-pass, T-fail or T-fill gives any other pass/fail result
for a measure, that measure is void for the run. T-fill records before the data that one fill bar inside a section is
enough to fail M1; that sensitivity is reported beside the M1 results and is not a reason to change M1 after the run.

## D3. Which realised boundary M2 uses (215-3, minor): fixed

When more than one realised boundary lies within +/- 1 bar of a declared boundary, M2 uses the nearest; on a tie, the
earlier one. M3 is unchanged (a hit needs any one).

## D4. Energy velocity (215-4, minor): fixed

Section 4's "mean vel over the range's note-ons" is the **note-weighted mean velocity**: the sum of the velocities of
all note-ons in the range divided by their number (not a mean of bar means). This is the reading behind the expected
12.09 for the T-fail CHORUS (bar-mean reading would give 11.65).

## D5. Partly declared ENERGY (215-5, minor): fixed

Sections without ENERGY are left out of M4. M4 is computed over the remaining sections when they carry at least 3
distinct ENERGY values; otherwise "not declared". The report gives, per song, the number of sections left out.

## D6. Scope status values (215-6, minor): fixed

The status column of the scope file may also take `hash_mismatch` (a file whose sha256 differs from the index) and
`unreadable` (a file that cannot be parsed). Both rows stay in the report with their reason (section 7). The dev rows
already committed keep `in_scope`; the new values apply to the MIDI-lane rows added by the section 2 rule.

## Disposition table

| Finding | Severity | Disposition |
|---|---|---|
| 215-1 | major | fixed (D2: T-fill with worked values; void rule covers it) |
| 215-2 | minor | fixed (D1) |
| 215-3 | minor | fixed (D3) |
| 215-4 | minor | fixed (D4) |
| 215-5 | minor | fixed (D5) |
| 215-6 | minor | fixed (D6) |

Counts: 6 findings; fixed 6, deferred 0, rejected 0.
