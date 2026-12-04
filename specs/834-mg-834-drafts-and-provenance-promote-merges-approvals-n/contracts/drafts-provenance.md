# Contract: drafts and provenance (MG-834, R6-258)

## promoteDraft (shared by AutonomousMode::promote and CollaborativeMode::promote; Run controls "Promote draft")

Preconditions unchanged (person actor with rationale, session open, bridge on main, collaborative milestones approved).

1. Stage `ws::stageMerge(song, <main branch id>, <draft head revision id>)` (MG-384 three-way merge, no writes).
   Errors pass through: `ws.merge.nothing` (draft already contained in main), `ws.merge.no_ancestor`, `ws.store.*`.
2. Fast forward (merge base == main head): proposed = draft head envelope (exact; previous behaviour).
3. Otherwise: conflicts -> refuse `ws.merge.conflicts` with message
   "<n> conflict(s) between the draft and main since the draft started: <kind> <identity> (<reason>), ... ; resolve them
   with Edit > Merge from branch; main is unchanged" (at most 8 items listed). No conflicts -> proposed = merged envelope.
4. Commit kind merge on main against the bridge token (first parent main head, second parent draft head) with the
   promote decision; stale and locked refusals from the service pass through. Then the `mode.decision` event.
5. `PromotionSummary` filled when requested.

## Run controls text (gui)

- Confirmation: "Promote the session's draft into main? The draft's changes are merged into main; edits made on main
  since the draft started are kept, and conflicting changes stop the promotion. The draft and its history are kept."
- Success: "main has one new version: draft <name> merged (<n> change(s) taken; main edits kept)" or, fast forward,
  "main has one new version equal to draft <name>; the draft is kept."
- Refusal: "Not promoted: <message>. Main is unchanged." (text, not colour).

## Composer session approval provenance (gui)

`approveRow` records `approvalProviderRef(proposal.author, sessionProfile, sessionModel)`; session candidates are saved
with the same reference.

## midigenesis_ws compose

JSON `report` gains `critique_detail` and `rounds_run`; text line:
`composed "<title>" offline: ... in <k> stages (critique stop: <stop>; <rounds_run> of <N> rounds ran; <detail>)`.
With `--rounds 0`: unchanged ("critique stop: none"). Exit codes unchanged (0 ok, validation exit when main changed).
