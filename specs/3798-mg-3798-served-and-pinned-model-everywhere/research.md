# Research: MG-3798

Sources are the product code at the branch head; nothing external was needed.

## R1 Which outputs name a model after a call

- Finding: session audit (`model`, `requested_model`, `pinned_model`), table of calls (`model`), factory cell record
  (`model_served`), factory run record (`served_model`, `requested_model`), direct call record (`model` on the opening
  line, which is the pinned one). Smoke evidence already compares `model` with `response_model` and is a test tool.
- Decision: the first five are the outputs of this feature.

## R2 One check instead of one rule per reader

- Decision: a list of the pairs of field names, and one walk over the JSON.
- Rationale: a new output that uses one of the known names is checked without new code.
- Alternatives: rename all fields to one pair. That breaks readers and hashed records.

## R3 "Not reported"

- Finding: the audit fills `model` with the requested name when the answer names none, so the two cases look the same.
- Decision: write `model_reported: false` in that case only, for answers that were accepted. Absent means reported.
- Rationale: all existing audits keep their meaning, and all other records keep their bytes.

## R4 The served name of a draft

- Finding: drafts are stored with the configured (pinned) name of the request. The served name of the answer is dropped.
- Decision: a second name in the draft's provenance, written only when it differs.
- Rationale: stored drafts are found by the hash of their bytes, so equal names must not change them.
