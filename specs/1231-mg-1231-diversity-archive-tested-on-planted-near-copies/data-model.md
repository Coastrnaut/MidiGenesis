# Data Model: MG-1231

## ArchiveDecision (ranking.h, in RankingResult::archiveDecisions, rank order)
- `index` (input index), `id`
- `decision`: `kept` | `merged` | `archive_full` | `all_unknown`
- `mergedInto` (optional input index of the kept candidate; set only for `merged`)
- `distance` (RMS objective distance to `mergedInto`; 0 otherwise)

## ArchiveMergeOptions (diversity.h)
- `nearCopyThreshold` = 0.8, in (0, 1]; `unitSteps` = 4, >= 1. Else `originality.bad_options`.

## ArchiveMergeExplanation
- `id`, `decision`, `mergedInto` (id, empty unless merged), `objectiveDistance`, `minDistance` (the archive threshold)
- `musicKnown`, `musicSimilarity` (0..1, only when known)
- `reason`: `near_copy` | `objective_vector_close` (merged only), empty for other decisions
- `explanation` (text), `cls` (class label, `unlabelled` when not given)

## ArchiveClassRate
- `cls`, `total`, `kept`, `dropped`, `notConsidered`, `keepRate` = kept/total, `dropRate` = dropped/total

## ArchiveMergeReport
- `entries` (one per ranked candidate, rank order), `classes` (label ascending), `disclaimer` (MG-270 text)
