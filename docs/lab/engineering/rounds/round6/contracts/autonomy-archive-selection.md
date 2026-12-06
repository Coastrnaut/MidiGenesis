# Contract: archive selection (MG-764, R6-095)

Selector name `archive` (MG-758 `CandidateSelector`). Pure function:

`buildArchive(candidates, settings) -> ArchiveReport`

1. Guard: a candidate with `guard_flagged`, or with a ceiling set and recurrence unknown or above the ceiling, is
   rejected with `orch.auto.select.recurrence`.
2. Order: satisfied hard checks desc, guard violations asc, Chebyshev score asc (R6-010 via the MG-761 objective),
   revision asc. A repeated revision is rejected as `duplicate_revision`.
3. The first candidate is kept (`best`).
4. Greedy flag: stop here (archive of 1).
5. Tier by tier (satisfied desc), candidates are admitted by MMR = lambda x relevance - (1 - lambda) x max similarity
   to the kept songs, relevance = (satisfied + 1 - chebyshev) / (hard_total + 1); a candidate whose similarity to a
   kept song is unknown (`similarity_unknown`) or >= threshold (`near_duplicate`) is rejected; ties by revision; at most
   `size` songs (`archive_full` for the rest).
6. Similarity: Jaccard of all-voices invariant fingerprints (MG-687), 4-step units.

Selection in the loop: the held archive, the current song and the pool are merged; if the archive's best is from the
pool and strictly better than the current song under the same order: stage it, `better` (in the selector the current
song goes first among candidates with an equal objective, so a tie never displaces it); else keep current, with
`guard` when every pool candidate was guard-rejected, or `not_better`. Fallbacks: archive revisions after the first.

Invalid settings (size outside 1..16; lambda, threshold or ceiling outside 0..1): `validateArchiveSettings` gives the
reason; the loop refuses a run whose selector reports it, with `orch.auto.loop.options`, before any step.

Offline, Qt-free, deterministic (the same set in any order gives the same report).
