# Research: Edit-op and lock commands (MG-689)

## R1 Edit rules
- Decision: reuse `roll::applyEdit` / `roll::validateEdit` (src/pianoroll/edit.cpp) and `roll::quantizePreview` /
  `quantizeEdit` (src/pianoroll/snap.cpp) for every op.
- Rationale: the plan requires the same op vocabulary and bounds as the piano roll; one rule set means the CLI cannot
  accept an edit the studio refuses (Yang et al. 2024, arXiv:2405.15793: validate and reject bad edits at once).
- Alternatives: a CLI-only note patcher (rejected: a second edit engine, rule drift).

## R2 Commit path
- Decision: `ws::envelopeWithScore` + `ws::gestureKind` + `WorkspaceService::commit` as `Actor::cli(override)`.
- Rationale: the document bridge builds the same envelope for a gesture; committing as the non-interactive person
  keeps the RP-179 lock-override rule (only `--allow-lock-override` clears a lock) and the service's single lock and
  stale check. The envelope (and its hash) does not hold the actor, so the CLI version equals the bridge version.
- Alternatives: `DocumentBridge::edit` (commits as the interactive person, which would bypass the override rule).

## R3 Locks
- Decision: track, section, note and chord locks are the score's lock flags; bar region locks are MG-443 region locks
  (Range scope) through `arrange::addRegionLock` / `removeRegionLock`.
- Rationale: these are the records the studio shows and the service checks (`orch::lockSummaryOf`, region locks).

## R4 Op file bound
- Decision: at most 512 ops, file at most 1 MiB, refused before any op is applied.
- Rationale: R6-067 clarification Q4; the bounded patch rule (C05-R2: bounded patches fail visibly).
