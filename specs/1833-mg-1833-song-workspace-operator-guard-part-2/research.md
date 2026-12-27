# Research: MG-1833

## R1 Inputs
- Decision: recorded calls = attempts.jsonl lines with `"kind": "call"` and `program`, `config`, `args`, `exit`
  (op_verbs.cpp:205-222); plan = the plan JSON's `steps` (each `argv`, `expected_exit`); registration = JSON with
  `model_requested`, `model_pinned` (served must equal it), `effort`, `timeout_s`; attempt records = JSONL lines with
  `attempt_id` and a `context` object with `model_requested`, `model_served` (list) and `effort`
  (tools/evidence/kit/records/fidelity.cpp:166-174); wire log = JSONL lines with `attempt_id` (kit,
  fidelity.cpp:317-324) or `request_id` (studio, src/orchestration/fullsong_records.cpp:465-485), lines with `announce`
  skipped, used only to join; or a legacy paid-lane wire log (src/analysis/corpus.cpp:311-326), lines with `event`
  `dispatch` (`id`, `model` = requested) and `result` (`id`, `response_model` = served), no effort.
- Correction (research through the lead, 2026-12-23, code at dbccf0228a): the first version of R1 put
  `model_requested`, `model_served` and `effort` on wire-log lines; no wire log carries them.

## R2 Comparison order
- Decision: count first (both counts reported), then pairwise by position: command line equality, exit within
  expected; an order mismatch is reported when the multiset of command lines matches but positions differ.
- Rationale: every drift kind gets its own named mismatch.

## R3 Exit codes
- Decision: 0 / 5 / 7 as the other evidence checks (backend-check, kit fidelity).
