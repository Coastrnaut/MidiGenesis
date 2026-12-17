# Research: MG-3647 coverage receipts

## R1. Where the actual changes come from
- Decision: the `evidence` blocks that `review_evidence.explain` puts on every scored review row (lane code, section,
  `events` with `id` and `changed_fields`, `omissions` with `id`, `added`, `removed`).
- Rationale: they describe what the applied edit actually did to the parent, after locks and native refusal, and they
  already carry stable event ids (`review_evidence.event_id`).
- Alternatives: diffing exported MIDI (loses lane and section identity); trusting the request (the bug being fixed).

## R2. Expected playable lanes of the parent
- Decision: export the parent MIDI, take every track with notes, and `chart-extract --track NAME --section S
  --boundary-policy preserve` in each touched section; the reply names the lane code and the editable and locked notes.
- Rationale: lane codes are what review evidence and leads use; the dialect, not the chart text, maps tracks to lanes
  (drum patterns split into KICK, SNARE and other lanes). Measured on funk-002: about 0.05 s per extract.
- Alternatives: parsing `PAT` lines (wrong for drum lanes, misses lanes defined by aliases); probing every dialect lane
  name (unknown list, more calls).

## R3. Arm kind and completeness
- Decision: `single-lane` when every request names one lane, else `all-part`. A single-lane arm is COMPLETE only when
  every eligible expected lane is tested or carries an untested outcome with reason, and no request is pending or failed.
  Receipts merge across runs of the same parent and lead.
- Rationale: one Morph call tests one lane, so a single-lane arm spans several runs (Codex steer 2a6dbd689 point 2).

## R4. Hashing and canonical JSON
- Decision: `review_evidence.canonical(..., "indent1")` for the file and `review_evidence.fingerprint` for the receipt
  hash (FR-010). The experiment workspace file is written through `review_queue.atomic`, which already uses them.

## R5. Visibility of the summary
- Decision: the summary is a field of the JSON result and is also printed on standard error by both command lines.
- Rationale: wrapper scripts capture stdout to files; the stderr line is seen in terminals and logs. Exit codes stay the
  same (spec clarification 1).
