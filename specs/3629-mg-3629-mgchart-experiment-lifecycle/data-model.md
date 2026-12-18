# Data model: MG-3629

All records are JSON files in a run workspace or in the shared catalogue folder. Source:
include/midigenesis/workspace/experiment_controller.h.

## Plan (`plan.json`, mg.experiment.controller/1, written once)

| Field | Meaning |
|---|---|
| title | three-digit catalogue id |
| question | the experiment's question |
| parent | the comparison parent's digest pair {source, midi} |
| original | optional trusted original O when the parent is a private step |
| evidence | optional documented new input digest (reopens a 9A route) |
| follow_up | whether this run is a follow-up for 9A |
| steps | declared order; each: id, when [{parent, predicate, polarity}], required, control, expect, group, input digest, audio |

Validation codes: `experiment.plan`, `experiment.cycle`, `experiment.dangling`, `experiment.predicate`,
`experiment.duplicate`. The plan digest is the SHA-256 of the canonical request.

## Observation (one per evaluated step)

state (completed, failed, timeout, refused, invalid); predicates; chart and midi scores and deltas; scored, eligible,
strict; source and MIDI digests; cause; seconds, peak and scratch bytes; cached; measurement_excluded; edit_size
(report only); detail; audibility (amendment 001).

## Receipt (`receipts/<step>.json`, mg.experiment.receipt/1)

The step's observation, its input digest and the receipt's own digest. Immutable; reused on resume when it still
matches its digest and inputs.

## Run record (`run.json`, rewritten atomically at every step boundary)

| Field | Values |
|---|---|
| state | queued, running, paused, completed, retained, failed |
| per-step state | pending, running, completed, failed, timeout, refused, skipped, alias, invalid; with reason and alias |
| stop | why the run stopped (for example cancelled, `paused: quiet`, `paused: disk pressure`, budget, `9A refused: ...`, interrupted) |
| lease generation, 9A route | from the catalogue lease and the title memory |
| memory_root, catalogue_root | where credit re-reads title memory and the shared credit |
| last_good | the last good pointer (FR-8): the newest step whose receipt was written, read back and verified; set only after the read-back (T014) |
| restored_from | on a resume, the step the run restored from: last_good when its receipt still verifies, else the latest step in declared order whose receipt does, else empty |

## Decision records

- result.json (mg.experiment.controller.result/1): the decision (retain or propose), per-step outcomes and the rules
  stamp; no timestamps or timings.
- proposal.json: only when a candidate is proposed.
- credit.json: written once from a strict-pass verdict; `{"already": true}` on the same verdict again.
- metrics-<n>.json: one per process (wall and CPU seconds, per-step seconds, cache use, scratch).

## Catalogue folder (shared by workspaces)

- leases/<title>.json: title, holder, generation, renewed (clock seconds), released.
- credits/<title>.json (amendment 001): one credit per title, keyed by title, plan digest and step.

Without `--catalogue` there is no title lease and credit stays workspace-only (credit.json); amendment 001 A2.

## Verdict (input, mg.accept.verdict/1 from accept.py)

title; verdict (`strict pass`, `retained reference`, `inconclusive`, `pending`, `error`); causes; hashes.final pair;
records of deltas against parent and O; sound decision; rules_stamp.

Readers of run.json (`lifecycle status`, inspect, credit, morph_stdio.py) read named fields of a JSON object, so the
added `last_good` and `restored_from` fields change nothing for them. result.json and proposal.json are unchanged.
