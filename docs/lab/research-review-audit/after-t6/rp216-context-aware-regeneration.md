# RP-216 Context-aware regeneration: protocol (fixed before the run) and report

Written 2026-12-10 ~19:55 EST by a research agent, outcome blind. Base commit 23c675bff. Spec:
`specs/rp-216-context-aware-regeneration/`.

Ledger acceptance (verbatim): "Protocol committed (sha) before the run; pre-registered comparison on dev fixtures;
every pre-registered measure reported; 0 RC1 records used".

**Fixed part.** Everything above "## Report" is fixed when the research lead commits this file. After that commit it
is never edited; a change is a dated deviation note in "## Deviation notes", and the original text stays. The binding
note (section 7) is filled before the run and changes no measure.

**Outcome blind.** Written without reading any run folder, cells file, MidiGenesis-out content, lane-log result field,
rulings-2026-12-10.md or holdout path. Run only after T6 (research's release of RC1 results) and after MG-1061/1062
land in a released binary; offline, 0 USD, on a copied released or bin-root `studio` named with its sha256 by a later
scoped brief; never a gate or slot build. No quality claim beyond the measured joins and lock integrity.

## 1. Sources

| Source | Where | Use |
|---|---|---|
| steer.md 844e3741f §8 | item 7 | scope |
| steer12-6-research-input.md | row 18 (l.26), §5 step 6 (l.134) | R-B after MG-1061/1062; not the 400 USD study's briefs |
| steer12-opp-10-18.md | OPP-11 (l.39-57) | baseline is chord-aware; section seams measure the wrong boundary; durations cut at the region end |
| steer12-research-input.md | OPP-11 row (l.54) | primary outcomes = actual-note join measures plus lock integrity (D_lock) |

## 2. Inputs and exclusions

| Id | Path | git blob |
|---|---|---|
| F1 | tests/fixtures/album/01_ignition.mgl | 0823ecb44869a1386887c306ae95ee47082e3dbd |
| F2 | tests/fixtures/album/02_long_watch.mgl | 12db0f6c329861e4c6c54217b8982b771e9766f1 |
| F3 | tests/fixtures/album/03_squall_line.mgl | 98c53cd1ceafa9a0b2db2a471381fb3d07d13a18 |
| F4 | tests/fixtures/album/04_first_light.mgl | 7f461dec20b8f37592e4f3577fb1357e3ad1554e |

Each fixture is compiled once at seed 7200 to give the base song. Excluded as inputs: every RC1 record, every MIDI-lane
song and every brief of the 400 USD study (the run log lists its input files; the check is that they are exactly the
four above).

## 3. Regions (24)

Target tracks: the bass track and one engine-driven harmony track per fixture. Every other track, including all LEAD
tracks (written themes), is locked during regeneration.

| Fixture | Harmony track | (a) 4 bars inside first verse | (b) 4 bars ending on the first verse's last bar | (c) 2 bars from the second verse's first bar |
|---|---|---|---|---|
| F1 | PAD | 9-12 | 17-20 | 37-38 |
| F2 | KEYS | 9-12 | 17-20 | 29-30 |
| F3 | CHORDS | 13-16 | 21-24 | 49-50 |
| F4 | KEYS | 9-12 | 17-20 | 29-30 |

Each row gives 3 regions on BASS and 3 on the harmony track: 4 x 6 = 24 regions.

## 4. Arms, seeds and pairing

- **Arm A**: the current chord-aware region regeneration (key, chords, meter and the track's register already passed).
- **Arm B**: arm A plus the declared context of MG-1061/1062 (neighbouring notes, motif, other-role onsets).
- **Seeds**: 7201, 7202, 7203, 7204, 7205. Each region x seed is run in both arms on the same base song: 120 pairs.

## 5. Measures

Notation: on the target track, "before note" = the last note starting before the region; "after note" = the first note
starting at or after the region end; "first" and "last" = the first and last notes starting inside the region. For the
harmony track use the highest pitch at that onset; for bass the lowest.

| Id | Kind | Formula | Direction | Planted clean | Planted broken |
|---|---|---|---|---|---|
| P1 | primary | entry join = abs(pitch(first) - pitch(before note)) in semitones | smaller = smoother | before C3, first C3 -> 0 | before C3, first B3 -> 11 |
| P2 | primary | exit join = abs(pitch(after note) - pitch(last)) | smaller = smoother | last G2, after G2 -> 0 | last G2, after F#3 -> 11 |
| P3 | primary | join chord-tone share = (first is a chord tone of the chord at its onset) + (last is one), divided by 2 | larger = more chord tones | C and G over C major -> 1.0 | C# and F# over C major -> 0.0 |
| D_lock | primary | number of notes outside the region or on locked tracks whose (track, pitch, onset, duration, velocity) changed | must be 0 | identical song -> 0 | one locked LEAD note moved one tick -> 1 |
| S1 | secondary | notes inside the region that end exactly at the region end tick (cut by the product) | reported beside P2 | notes ending before the end -> 0 | 2 notes ending at the end -> 2 |
| S2 | secondary | register drift = abs(mean pitch inside region - mean pitch of the track's notes in the 4 bars before and 4 bars after) | smaller = closer | equal means -> 0 | region raised an octave -> 12 |
| S3 | secondary | the MG-1061 region-join diagnostics as landed (named in the binding note) | reported as given | as MG-1061's own planted cases | as MG-1061's own planted cases |

The planted cases are run first in the run; a measure whose clean and broken cases do not give the values above is
**void** for the run (reported void). A missing before or after note makes P1, P2 or S2 "not applicable" for that pair
(counted).

## 6. Analysis (descriptive, paired)

Per measure: the median of arm A, the median of arm B, the median paired difference (B - A), and the counts of pairs
where B is better, equal or worse by the measure's direction; also by track (bass, harmony) and region type (a, b, c).
Identical outputs in both arms are counted as "identical", not as a tie favouring either arm. No p-value, no claim
family, no quality claim.

Failure classes (each pair lands in exactly one): complete with D_lock = 0; complete with a lock violation (D_lock > 0);
failed in A (exit code); failed in B (exit code); failed in
both. "Not applicable" is counted per measure, not as a pair class.

## 7. Binding note (filled before the run)

MG-1061/1062 landed command and field names, binary sha256, date EST: *open (blocked: MG-1061/1062 land)*.

## Deviation notes

*None.*

## Report

Status: **open (blocked: T6; MG-1061/1062)**. Protocol sha: *(research lead commit)*. Run log: *(path)*.

Planted cases: *( )*; void measures: *( )*. Input check (exactly F1-F4; 0 RC1 records): *( )*.

| Measure | Pairs | Median A | Median B | Median B - A | B better | Equal | B worse | Not applicable |
|---|---|---|---|---|---|---|---|---|
| P1 | | | | | | | | |
| P2 | | | | | | | | |
| P3 | | | | | | | | |
| D_lock | | | | | | | | |
| S1 | | | | | | | | |
| S2 | | | | | | | | |
| S3 | | | | | | | | |

| Failure class | Pairs |
|---|---|
| complete, D_lock = 0 | |
| failed in A | |
| failed in B | |
| failed in both | |
| complete, lock violation | |
