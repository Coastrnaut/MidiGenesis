# Data Model: MG-215 Genre specialist

## GenreTarget

| Field | Type | Notes |
|---|---|---|
| id | string | `tempo`, `meter`, `key_mode`, `harmonic_rhythm`, `role:<role>`, `engine:<track>`, `metric:<metric id>` |
| expected / actual | string | human-readable values |
| status | string | met, missed, excepted, unknown |
| source | string | `genre profile <id>` or the style-target rationale |
| advisory | bool | engine and metric targets |
| bars | int list | 1-based localized bars (metric targets), empty = whole piece |
| tracks | string list | linked tracks |
| exception | string | reason when excepted |

## GenreException

target (a target id), reason (non-empty), owner (`user` by default), origin (`request` or `intent`).

## GenreMatch

profile, family, score = met / (met + missed) over core targets, met, missed, unknown.

## GenreFinding

code (`genre.target_missed` warning for core targets, info for advisory; `genre.exception` info; `genre.unknown_profile`
info; `genre.unused_exception` info), severity, bar, target, tracks, explanation.

## GenreReview

profile, family, metric style, selection (request, intent, best_match), ranking (top 5), targets, exceptions,
findings, summary, commentary, provenance, error (`orch.genre.unknown_profile`, `orch.genre.artist_reference`,
`orch.genre.bad_exception`, `orch.genre.no_profile`).

## GenreRequest / GenreCandidate / GenreResult

Request: profile (catalog id), targets (`tempo`, `engines`; empty = both), exceptions, style hint, candidates (1..8).

Candidate: id, target (`tempo` or `engine:<track>`), track, strategy, before, after, seed, kind (PlanRevision for
tempo, Transaction for engines), transaction or plan, honoured exceptions, score, rationale, source.

Result: candidates, dropped (excepted, locked, out-of-scope, failed dry runs, each with its reason), error
(`orch.genre.bad_request`, `orch.genre.artist_reference`, `orch.genre.infeasible`), provenance.
