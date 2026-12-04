# Harmony specialist (MG-206)

`include/midigenesis/orchestration/harmony_specialist.h` (mg_core, Qt-free). Role id `harmony_specialist`.

## Review

`reviewHarmonyPlan(snapshot)` lists every score chord with its 1-based bar, section, key in force (MGL modulations
included) and lock flag. It also reports:

- the harmonic rhythm of each section (chord changes per bar),
- key changes (`"D major@3"`),
- a voicing check of every non-muted harmony-role track (pad, piano, chords, strings) at every chord.

The notes that form a voicing are those sounding at the chord start, plus notes starting within the first eighth of
a beat after it. Tracks that sound fewer than two notes there are skipped as textures.

Findings:

| Code | Severity | Meaning |
|---|---|---|
| `harmony.voicing_invalid` | warning | a voicing breaks the rule below (names bar, chord, track, pitches, rule) |
| `harmony.rhythm_fast` | info | more than 2 chord changes per bar in a section |
| `harmony.rhythm_slow` | info | fewer than 1 change per 4 bars in a section |
| `harmony.key_change` | info | the key in force changes at a chord |

## Voicing rule (`voicingProblem`)

A voicing is valid when all of the following hold:

1. It has at least min(3, chord tones) distinct pitches.
2. Every pitch is a chord tone.
3. The root sounds.
4. Adjacent upper voices (everything above the lowest note) are at most 12 semitones apart.
5. Every pitch lies inside the track's MGL `REGISTER` when one is set.

When a voicing fails, the specialist reports the first rule it breaks as `too_few_notes`, `non_chord_tone`,
`missing_root`, `spacing` or `register`.

## Progression candidates

`planProgressions(snapshot, request, ctx)` builds each candidate as follows:

1. Each candidate runs one catalog MG-227 harmonic map (`hp_*`, taken from `GeneratorRegistry::builtin()` with
   registry defaults and the substream named by the id). The list is rotated by `ctx.seed`, and at most
   2 x candidates strategies are tried.
2. The map covers the expanded harmony with one or two chords per bar.
3. The map's spans are spelled as chord symbols.
4. If the last bar is free, the harmony is forced to end on the tonic.

Kept bars are never changed. A bar is kept when it:

- holds a user-locked chord,
- sounds in a locked section,
- lies in an MGL harmony lock range, or
- lies in a repeat group.

Every candidate is tried on a private copy of the project; the shared state is never touched. The dry run applies:

- `revise_chord` for each changed bar,
- an optional `adjust_track` engine change (only voice-leading, progression or texture strategies),
- `regenerate_phrase` for every unlocked harmony track in every affected, unlocked section.

The MG-202 lock invariant must hold after the dry run. The specialist then checks the regenerated voicings.

Ranking puts fully valid candidates first. Within each group, candidates are sorted by:

score = 0.6 x valid share + 0.2 x (1 - mean movement / 12) + 0.2 x tonic ending

Ties are broken by id. Locked tracks are left out of the proposal, and the rationale says why.

`harmonyProposal(snapshot, candidate)` returns the candidate's transaction as an MG-202 request. Nothing changes
until the user approves it. The state then re-checks staleness and locks.

## Modulation and voicing style

`modulationProposal(snapshot, {harmony, target, bar, voicing})` returns an MG-202 plan revision that:

- adds MGL `MODULATE` at the harmony bar (2..bars),
- places the modulation planner's pivot chord in the bar before the boundary,
- writes V and I of the new key at the boundary and in the following bar,
- optionally sets the harmony's voicing style (close, open, drop2, drop3 or spread).

Locked or repeat-group bars keep their chords, and the rationale names them.

## Provider policy

The review can add an optional commentary. It uses one bounded, minimized call over the symbolic findings only
(MG-203 policy). Invalid answers fall back offline, and the reason is recorded. Mock providers are labelled as
protocol tests. Findings, checks and candidates are identical with and without a provider.

## Sources

- S002 (perceptual voice-leading rules)
- S014 (voice-leading distance)
- S016 (key and harmony inference)
- S008 (pivot regions, used as rationale only)

The rules, thresholds and ranking are original. No progression or voicing table is copied.
