# Research: MG-282 Campaign improvements

## Existing scope

- MG-129 campaign (`campaign.h`): job-level checkpoint with integrity hash, resumable per job, measured CPU/wall time. Kept unchanged (frozen format and tests).
- MG-091 evolution, MG-281 critic-guided search and offline critic, project files (canonical JSON + content hash).

## Decisions

- **New staged format instead of extending MG-129.** Rationale: preserves the historical gate and checkpoint schema; the new schema names (`midigenesis.staged-campaign`, `midigenesis.staged-checkpoint`) avoid confusion. Alternative: version 2 of the MG-129 checkpoint — rejected (would change its loader and tests).
- **Stages always reload inputs from artifacts.** Rationale: the uninterrupted path and the resumed path are then the same code path, which makes equality structural, not coincidental. Alternative: keep in-memory compositions between stages — rejected (a resumed run would differ if serialization lost precision).
- **Hash chain lineage** (each entry hashes its canonical body including the parent hash) plus a checkpoint integrity hash; artifacts verified against their recorded hashes on resume.
- **Budget unit for refinement = proposals** (MG-281). Note cap checked after evolve.
- **Wall-clock budget** optional and documented as machine dependent (same reasoning as MG-129, which disables per-job time budgets).
- **Finalists** ranked by composite score then id; labelled as metric scores.

## Sources (register)

- S050 Evolutionary Computer Music and S049 GenJam inform long-running evolutionary sessions (informs MG-282 in the register). No new sources; the checkpoint/lineage design is original engineering.
