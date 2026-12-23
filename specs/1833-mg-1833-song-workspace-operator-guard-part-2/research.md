# Research: MG-1833

## R1 Inputs
- Decision: recorded calls = attempts.jsonl lines with `"kind": "call"` and `program`, `config`, `args`, `exit`
  (op_verbs.cpp:205-222); plan = the plan JSON's `steps` (each `argv`, `expected_exit`); registration = JSON with
  `model_requested`, `model_pinned` (served must equal it), `effort`, `timeout_s`; wire log = JSONL lines with
  `attempt_id`, `model_requested`, `model_served`, `effort` (lines with `announce` skipped, as kit fidelity does).
- Open: the wire-log field names for served model and effort follow the kit fidelity record names; research confirms
  them against a real wire log before implement (named as a ruling in the report).

## R2 Comparison order
- Decision: count first (both counts reported), then pairwise by position: command line equality, exit within
  expected; an order mismatch is reported when the multiset of command lines matches but positions differ.
- Rationale: every drift kind gets its own named mismatch.

## R3 Exit codes
- Decision: 0 / 5 / 7 as the other evidence checks (backend-check, kit fidelity).
