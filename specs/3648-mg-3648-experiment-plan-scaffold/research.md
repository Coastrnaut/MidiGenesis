# Research: Experiment plan scaffold

## R1 How to read 1-based note indices the way the runner applies them
- Decision: `midigenesis chart-extract CHART --dialect D --lane CODE --section N --boundary-policy preserve`, using
  `request.notes` in the order returned; the index is the 1-based position in that list; `start` is section-relative.
- Rationale: the runner's indexed edits (chart_review) address the same extract; atomic_bundles_test builds its swap
  bundle from these values.
- Alternatives: reading the MIDI (track order differs from chart lanes; rejected); parsing the chart text (duplicates
  the native reader; rejected).

## R2 Which lanes and sections to compare
- Decision: sections 1..N from the parent's `SECTION` lines; lanes from coverage.expected(parent, all sections)
  (every exported track with notes, mapped to its lane code by chart-extract), plus any lane of the step found the same
  way. A step with a different section count is refused.
- Rationale: one lane list shared with the coverage receipt (MG-3647); no hard-coded dialect lane table.
- Alternatives: a fixed funk lane list (breaks other dialects; rejected).

## R3 Notes added or removed
- Decision: refuse, naming lane, section and both counts; point to a lane replace (MG-3644).
- Rationale: indexed edits cannot add or remove notes, and a guessed pairing would make the plan inexact.

## R4 Proving "exactly"
- Decision: run the written plan with `run(plan, plan folder, scratch, workers=1, seconds=300)` in a fresh temporary
  workspace and compare the choice row's `source_sha256` with sha256(S); the row's pair is kept whether or not it is
  eligible (runner fix item 5), but only the hash is needed.
- Rationale: the runner itself is the validator (AC-1); non-note byte differences (tempo, comments) show up as a hash
  mismatch.
- Alternatives: re-implement the chart writer in the scaffold (duplicate logic; rejected).

## R5 Allowed kit and mix values
- Decision: `^[0-9a-f]{64}$` (a registered kit or mix digest, as audio staging and register_queue record them) or
  `symbolic` (no audio staged). Refusal message: `kit must be a 64-hex sha256 of a registered kit, or "symbolic" (no
  audio staged); got "none"`. Enforced by the scaffold only (clarification 1).
- Alternatives: a closed list of kit names (no such registry exists in the package; rejected).

## R6 Documentation inside the plan
- Decision: a top-level `"$fields"` object (field name → one-line meaning), accepted and ignored by the runner. It is
  part of the plan bytes, so it is pinned with the plan fingerprint.
- Alternatives: a sidecar README file (gets separated from the plan; rejected).
