# Bass specialist (MG-208)

`include/midigenesis/orchestration/bass_specialist.h` (mg_core, Qt-free). Role id `bass_specialist`.

## Review (`analyseBass`)

The bass track is the named track or, failing that, the first bass-role track. With no bass track, the review returns
`orch.bass.no_bass`.

The kick is GM keys 35 and 36 on one of these:

- the named kick track,
- otherwise, every drums-role or channel-10 track.

The register is the track's MGL `REGISTER` or, without one, E1..G3 (28..55).

| Code | Severity | Meaning |
|---|---|---|
| `bass.register` | warning | a bass note outside the register |
| `bass.no_note_at_change` | info | no bass note at a chord change (sounding at it, or starting within a sixteenth after it) |
| `bass.non_chord_tone` | warning | the bass sounds no chord tone at a chord change |
| `bass.flam` | warning | a kick starts within a thirty-second note of a bass onset but not on it |
| `bass.collision` | warning | a bass note overlaps a note below MIDI 60 on another pitched track at the same pitch or a semitone interval class (octaves allowed) |
| `bass.empty` | info | no bass notes; all rates 0 |

Rates:

- **register compliance**: share of bass notes inside the register.
- **chord-tone share** and **root share**: share of chord changes where the bass sounds a chord tone, or the root.
- **kick alignment**: bass onsets that share a tick with a kick, divided by all bass onsets; -1 without kick notes.

Counts: flams, collisions, and locked collisions (collisions of user-locked bass notes).

## Candidates (`proposeBassLines`)

A request names a bass track (optional), a plan section, a candidate count (1..8) and, optionally, a strategy list and
a kick track. Strategies are catalog strategies of category bass that support the bass role.

Each attempt (strategy x seed, round-robin, at most 4 x candidates) is dry-run on a private copy: `adjust_track`
(engine) followed by `regenerate_phrase` (section, seed).

An attempt is dropped when:

- any note in the section lies outside the register,
- any non-locked bass note collides,
- it is closer than 0.1 Jaccard distance over (tick, pitch) events to the current line or to a kept candidate.

Ranking: score = 0.35 x chord-tone share + 0.15 x root share + 0.3 x kick alignment (0.5 without a kick) + 0.2 / (1 + flams).

## Locked patterns

A locked bass track or section is refused with `orch.bass.locked`. User-locked bass notes (for example, all notes
of one bar) are kept by MGL during regeneration, and the MG-202 lock invariant checks them on every dry run and again
at staging.

Their collisions are still reported, but they never disqualify a candidate, because the user chose to keep them.

`bassProposal(snapshot, candidate)` returns the transaction as an MG-202 request authored by `bass_specialist`.

## Provider policy

The review can add an optional commentary over the symbolic findings only (MG-203 policy). Mock providers are labelled
as protocol tests, and the measures are identical with or without a provider.

## Sources

- S060 (orchestral grouping and masking)
- S061 (voice denumerability)
- S020 and S025 (bass and kick coordination in groove, as motivation)

The rules are symbolic rules of thumb, not perceptual measurements. No transcribed bass line or artist style is used.
