# Counterpoint specialist (MG-210)

`include/midigenesis/orchestration/counterpoint_specialist.h` (mg_core, Qt-free). Role id `counterpoint_specialist`.

## Voice pairs

The review covers two kinds of voice pair, skipping drum and percussion tracks:

- every pair of **single-line tracks** (never more than one sounding note). The track with the higher mean pitch is
  the upper voice;
- every **two-voice track** (never more than two sounding notes), split into an upper and a lower voice by pitch
  continuity:
  - a free voice takes the next note;
  - with both voices free, the nearer last pitch wins; an empty voice takes the note only when the other voice is
    more than a fifth away;
  - two notes starting together are paired with the least total movement.

Tracks with three or more simultaneous notes are not split. When such a track is named explicitly, the review reports
`cp.texture`. With no pair at all the review returns `orch.cp.no_voices`.

Within one track, a crossing is visible only where continuity requires it, for example when voices enter one after the
other. Between two tracks, crossings are exact.

## Rules and styles

A **simultaneity** is every onset of either voice at which both voices sound. **Dissonant** interval classes are 1, 2,
5, 6, 10 and 11; the fourth counts as dissonant in two voices. A **strong beat** is the bar line, plus the half bar in
meters with an even numerator of at least 4.

| Code | Meaning |
|---|---|
| `cp.crossing` | the upper voice sounds below the lower voice. A warning, or informational and `allowed` when the style allows crossings |
| `cp.parallel_perfect` | both voices move in the same direction from a fifth to a fifth, or from an octave or unison to an octave or unison |
| `cp.strong_dissonance` | a strong-beat dissonance that is not a prepared suspension: one voice held over, then falling by step. With `none`, every strong-beat dissonance is reported |
| `cp.weak_dissonance` | a weak-beat dissonance entered or left by leap (more than 2 semitones) |
| `cp.dissonance_share` | the share of dissonant simultaneities is above the ceiling |
| `cp.spacing` | the voices are further apart than the maximum |
| `cp.similar_run` | more consecutive similar-motion steps than allowed |
| `cp.texture` | a named track sounds more than two notes at once |

| Style | Crossings | Parallel perfects | Strong-beat dissonance | Weak-beat stepwise | Ceiling | Spacing | Similar run |
|---|---|---|---|---|---|---|---|
| `species` (default) | forbidden | forbidden | prepared suspension only | yes | 0.35 | 19 | 3 |
| `free` | forbidden | forbidden | free | no | 0.5 | 24 | 5 |

You can override any field. The ceiling must be 0..1, the spacing 1..48 and the similar run 1..64. An invalid style
returns `orch.cp.bad_request`.

Each pair also reports measures: simultaneities, crossings, parallels, dissonances and dissonance share, contrary
share and rhythmic independence. Contrary share is contrary steps divided by the steps where both voices move.
Rhythmic independence is the onsets of only one voice divided by all onsets.

## Two-voice passages (`proposeCounterpoint`)

A request names a track, a plan section, a style, a candidate count (1..8) and optional strategies. The strategies
are the registered `counterpoint` and `canon` strategies whose roles include the track's role, in catalog order
rotated by the seed. Each attempt (strategy x seed, at most 4 x candidates) is one MGL transaction:

1. `adjust_track` sets the engine;
2. `regenerate_phrase` regenerates the section.

Each attempt is dry-run on a private copy with the MG-202 lock invariant. It is kept only when all of these hold:

- the section is two-voice;
- it has at least 4 simultaneities;
- it has **zero violations of the style**, so no crossing the style does not allow;
- it is at least 0.1 (Jaccard over (tick, pitch)) away from the current part and from every kept candidate.

Every other attempt is listed in `dropped` with its reason. When none is kept, the result is `orch.cp.infeasible`.

Ranking: score = 0.4 x contrary share + 0.3 x rhythmic independence + 0.3 x dissonance control, where control is
1 - share / ceiling. Each candidate also carries the registry metrics `voice.crossing_rate` and
`voice.parallel_perfect_rate` of its dry-run score. These are descriptive, whole-composition values and are not used
for filtering.

## Locks and proposals

A locked track or section is refused with `orch.cp.locked`. Locked notes are kept by MGL and checked by the MG-202
lock invariant on every dry run and approval. `counterpointProposal(snapshot, candidate)` returns an MG-202
transaction request authored by `counterpoint_specialist`.

## Provider policy

The review can add an optional commentary over the symbolic findings (MG-203 policy). Mock providers are labelled as
protocol tests.

## Sources and limitations

- S001 (Fux, ed. Mann): species rules.
- S002 (Huron): the perceptual basis for avoiding parallel perfects and crossings.
- S061 (Huron): voice separation by pitch proximity.

The thresholds are original defaults; spacing 19 and similar run 3 match the MG-229 generator constants. They are
pedagogical defaults, not claims about any historical style. Only two voices are covered. No exercise, melody or
artist style is copied.
