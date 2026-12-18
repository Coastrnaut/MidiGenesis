# Data Model: Experiment audibility guard (MG-3627)

## Plan additions
- `audibility` (optional): {setup: {path, sha256}, receipts: folder path}; exactly these keys; local only.
- `keymap` (optional): {path, sha256, report_only?: bool}.

## Low note
{track, tick, key, velocity, parent_min}, where parent_min = minimum velocity of the parent's notes on the track with that name.

## Row `audibility` record
- ok without low notes: {outcome: "ok", new_low_notes: 0, receipts_needed: 0}.
- no binding: {outcome: "refused", new_low_notes, reason: "no audibility receipts bound", notes: [low note + status "refused", reason "no receipt for this cell"]}.
- check ran: {outcome: ok|refused, new_low_notes, proven, refused, notes: [non-proven rows with cell_id, status, reason]}.
- check failed: {outcome: "refused", new_low_notes, reason: "audibility check failed: ...", notes: [low notes, status refused]}.
- decision 140 refusal overrides: outcome "refused", reason "decision 140: silent_new N[, needs_probe M]".

## Row `silent` record (decision 140)
silent_new, unknown_new, refused, codes, lanes, receipts.

## Transition
shortlist -> guarded shortlist (only outcome ok); recommendation = first guarded choice or none.
