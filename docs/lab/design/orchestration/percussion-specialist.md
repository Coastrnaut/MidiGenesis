# Percussion specialist (MG-209)

`include/midigenesis/orchestration/percussion_specialist.h` (mg_core, Qt-free). Role id `percussion_specialist`.

## Playability review (`analysePercussion`)

A drum track is any track with role drums or percussion, or on MIDI channel 10. Without one, the review returns
`orch.perc.no_drums`.

| Code | Meaning |
|---|---|
| `perc.channel` | the track is not on MIDI channel 10, where General MIDI percussion sounds |
| `perc.unmapped_key` | a key outside the GM percussion keys 35..81 |
| `perc.timing` | a hit more than PPQ/24 ticks from the sixteenth and sixteenth-triplet grids (offset reported) |
| `perc.duplicate` | the same key struck twice at one instant |
| `perc.limbs` | more than two hand-played or two foot-played keys at one instant (feet: 35, 36, 44) |
| `perc.hihat` | a closed (42) or pedal (44) hi-hat sounding together with an open hi-hat (46) |

The review profiles every bar of every drum track by its hit count. The last bar of each section is a **fill** when
either of these holds:

- its hits are at least 1.5 times the mean of the section's other bars;
- it contains a tom (41, 43, 45, 47, 48 or 50).

A track is **playable** when it has no findings.

## Grooves (`proposeGrooves`)

A request names a drum track (optional), a plan section, a genre profile (optional), a candidate count (1..8), a
hits-per-bar range (inclusive, 0 = unbounded) and a fill request.

Strategy order:

1. With a genre, its profile's drum strategy (MG-250 catalog) comes first. A genre without drums falls back to the
   catalog, and the rationale says so.
2. The other catalog strategies of category drums that support the track role follow.
3. Without a genre, the catalog order is rotated by the seed.

Each attempt (strategy x seed, at most 4 x candidates) is dry-run on a private copy:

1. `adjust_track` sets the engine and, when needed, channel 10.
2. `regenerate_phrase` regenerates the section.

An attempt is kept only when all of these hold:

- it has no playability finding in the section;
- it lies inside the hits-per-bar range;
- it has a fill when one was requested;
- it is at least 0.1 (Jaccard over (tick, key) hits) away from the current part and from every kept candidate.

A genre strategy whose part is not playable is never kept. It is tried first and dropped with the reason. For
example, the techno profile's strategy currently sounds a closed and an open hi-hat together.

Ranking: score = 0.4 x genre match + 0.3 x density fit + 0.3 x fill. The density fit is measured against the
range midpoint, or against the current density when the range is unbounded.

## Locks and proposals

A locked drum track or section is refused (`orch.perc.locked`). User-locked hits survive through MGL and the MG-202
lock invariant.

`percussionProposal(snapshot, candidate)` returns an MG-202 transaction request authored by `percussion_specialist`.

## Provider policy

The review can add an optional commentary over the symbolic findings only (MG-203 policy). Mock providers are
labelled as protocol tests.

## Sources and limitations

- S086: the official General MIDI page. Its register entry records that the percussion table was not verified from
  it, so the key range is the widely published GM1 assignment already used by the project, and no verification is
  claimed.
- S021: grid onsets.
- S020: microtiming, as motivation only.

The limb model is an original rule of thumb, not a performance study. No recording, named pattern or artist style is
used.
