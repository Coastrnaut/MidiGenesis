# Metric card: `pitch.relative_register_shift_jsd`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | relative_register |
| kind | descriptor |
| formula | L = lowest pitch of the song's pitched notes (role not drums/percussion, duration > 0); relative band = (pitch - L) div 12; per section, duration-weighted histogram of relative bands of pitched notes starting in it; raw = mean Jensen-Shannon divergence (log2, 0..1) between consecutive sections that contain pitched notes; normalized = raw; invariant under transposition within the MIDI range, pitched lanes only (core.relative_register_metamorphic) |
| units | JS divergence (bits, 0..1) |
| scope | section |
| direction | larger register change between consecutive sections, measured from the song's lowest note |
| unknown when | fewer than two sections containing pitched notes |
| source | original implementation; octave bands counted from the song's lowest pitched note (research ruling MG-1485, 2026-12-19) |

## Validity record

| field | value |
|---|---|
| construct | estimates: larger register change between consecutive sections, measured from the song's lowest note |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: original implementation; octave bands counted from the song's lowest pitched note (research ruling MG-1485, 2026-12-19) |
| known failure modes | drum and percussion lanes are excluded; the invariance under transposition holds only within the MIDI range and for pitched lanes (a transposition that clips a note at 0 or 127 changes the value; core.relative_register_metamorphic) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | octave bands are counted from the song's lowest pitched note, which moves with every note; invariant for transpositions that keep every pitched note in 0..127 (pitched lanes only; core.relative_register_metamorphic: +1, +7, +12, -12, -5) | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: counts notes starting inside each section; section bounds are bars and do not move with a sub-beat shift | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: compares consecutive sections or the first section of a type; reordering changes which sections are compared | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
