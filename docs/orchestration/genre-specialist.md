# Genre specialist (MG-215)

`include/midigenesis/orchestration/genre_specialist.h` (mg_core, Qt-free). Role id `genre_specialist`.

Profiles are the MG-250 catalog only: generic stylistic conventions with no artist, work or recording, and no claim
of authenticity. Targets are conventions to state and check, never measures of quality.

## Explicit style targets (`analyseGenre`)

| Target | Expected | Measured | Status |
|---|---|---|---|
| `tempo` | preset tempo range | every tempo of the score's tempo map | met when all lie in the range; otherwise missed with a graded penalty (soft range) |
| `meter` | profile metre | every metre of the time map | met when all match |
| `key_mode` | preset default key scale (major, minor, ...) | score key scale | met when equal |
| `harmonic_rhythm` | preset bars per chord | mean chord duration in bars | met within 0.5x..2x, otherwise missed with a graded penalty; unknown without chords |
| `role:<role>` | a track of each profile role with notes | tracks of that role with notes | met when one exists |
| `engine:<track>` (advisory) | the profile strategy for the track's role | the plan engine | met when equal; only tracks of profile roles |
| `metric:<id>` (advisory) | the advisory range of the matching metric style | normalized registry value | met within, missed outside, unknown when the metric is unknown |

The metric style is the profile id when it names a metric style (`house`, `funk`, `rock`, `hiphop`, ...), otherwise
the family (`classical` -> `common_practice`, `popular` -> `pop_rock`, `electronic` -> `electronic`), otherwise none.
Missed metric targets are localized to the up to three most deviating bars (MG-272). Missed advisory targets are
informational. Tracks whose role the profile does not list get no target.

### Soft ranges

Ranges are conventions, never hard limits; nothing is rejected for lying outside one. For the range targets (`tempo`,
`harmonic_rhythm`) the review reports the **deviation**, the relative distance outside the range
(`gen::rangeDeviation`: (low - v) / low below, (v - high) / high above; the largest over all tempos), and the
**penalty** = min(1, deviation / 0.25) (`gen::softRangePenalty`). A tempo 2 BPM below the house range (118-128) has
deviation 0.017 and penalty 0.07; 100 BPM has deviation 0.153 and penalty 0.61. A missed range target is an info
`genre.target_missed` up to 10% outside (`gen::kSoftRangeWarnDeviation`, the same band the AI constraint parser uses
before it notes an unusual tempo) and a warning beyond; the explanation states the percentage and the penalty.
Categorical core targets (`meter`, `key_mode`, `role:<role>`) have penalty 1 when missed and are warnings. Values
within 0.01% of a bound count as inside (tempo map rounding).

## Selection

The request profile (must be a catalog id: `orch.genre.unknown_profile`), else the first `genre` intent constraint
naming a catalog profile (`intent`; others give an info `genre.unknown_profile` and are ignored), else the best match
(`best_match`). `rankGenreProfiles` scores every profile by (met + sum over missed of (1 - penalty)) / (met + missed) over the core
targets (a tempo just outside the range keeps most of its credit), ties in catalog order; the review shows the best five.

## Transparent exceptions

Every exception is a record: target, reason (required, else `orch.genre.bad_exception`), owner and origin.

- **intent**: a hard intent constraint of kind tempo (a number outside the range), meter (`N/D` different from the
  profile) or key (naming the other mode) excepts that target, with the reason "hard intent constraint '<id>' (<value>)
  takes precedence over <expected>".
- **request**: `GenreOptions::exceptions` / `GenreRequest::exceptions`; one naming no target gives `genre.unused_exception`
  (refused in proposals).

Excepted targets have status `excepted`, carry the reason, appear in `exceptions` and as an info `genre.exception`
finding, and are never adapted.

## Adaptation (`proposeGenre`)

| Target | Change | Check |
|---|---|---|
| `tempo` | plan revision: every tempo outside the range moves to its nearest bound | every tempo in range; every note unchanged (a plan revision that changes the time map is compiled fresh, as MG-202 staging does; the lock invariant refuses it when locked material would be lost) |
| `engine:<track>` | transaction: `adjust_track` engine = profile strategy, `regenerate_phrase` in every section the track plays (seed ctx.seed) | only that track's notes change; the plan engine equals the strategy |

Excepted targets, locked tracks, tracks with a section override engine, unregistered strategies, and the targets
outside the role's scope (metre and key: lead composer; harmonic rhythm: harmony specialist; missing roles:
orchestrator; metric conventions: reported only) are listed in `dropped` with their reason. At most `candidates`
(1..8); tempo candidates are scored by the core-target score after the change, engine candidates by the share of
engine targets met. `genreProposal` returns an MG-202 plan revision or transaction authored by `genre_specialist`.

Errors: `orch.genre.bad_request`, `orch.genre.artist_reference`, `orch.genre.infeasible`.

## No imitation

`artistReference` detects (case-insensitively) "in the style of", "style of", "sounds like", "sound like", "imitate",
"imitation of", "cover of", "copy of", "like the song", "like the band". A style hint containing one is refused with
`orch.genre.artist_reference`; provider commentary containing one falls back to offline.

## Provider

Optional, through `askProvider` (MG-203 policy); a mock is labelled as a protocol test.

## Sources

S018 (Krumhansl et al., culture-dependent tonal expectations) and S020 (Witek et al., style-dependent groove
responses): targets are stated as conventions of a style, not universal norms. Metric ranges are the documented,
uncalibrated MG-261/264/265 conventions.
