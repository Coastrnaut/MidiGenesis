# Data model: MG-594 Contextual AI actions

## EditorContext (view state, never stored as such)
| Field | Type | Rule |
|---|---|---|
| surface | layered_roll / classic_roll / timeline | |
| notes | StableId[] | selected notes (may be empty) |
| tracks | StableId[] | selected tracks |
| activeTrack | StableId | 0 = none |
| fromBar, toBar | int | 1-based inclusive section/range; 0 = none |

## ContextTarget (derived)
- selection: bars = first..last bar of the selected notes; tracks = the notes' tracks; notes = the selection.
- section: bars = fromBar..toBar; tracks = selected tracks, else every track with notes in the range.
- track: whole song (bars 1..last bar); tracks = active track, else the first selected track.
- lockedTracks = target tracks with `locked`, removed from `tracks`; empty `tracks` -> `ctx.locked`.
- Errors: `ctx.empty` (nothing to act on), `ctx.locked`, `ctx.bars` (outside 1..100000).

## ContextActionRequest
action (regenerate/vary/revise), target kind, context, text (0..2000 bytes; required for the provider route), seed
(0..2^53-1), count (vary 1..8; regenerate and revise 1), edit (revise offline: transpose/velocity/remove/lengthen +
amount), route (offline/provider), providerProfile ("offline" for offline, `pp_` + 16 hex for provider), model label
(<= 128 bytes), mock flag. Errors: `ctx.count`, `ctx.seed`, `ctx.text`, `ctx.edit`, `ctx.profile`.

## ContextActionPreview (read-only)
target, branch, base revision, engine label, route text, alternatives (index, seed, added/removed/modified, skipped locked
notes, outcome change/no_change/refused + code), payload hash/size/scope text (provider), digest =
SHA-256(base revision id + canonical request JSON).

## Records (events, subject = workspace id)
- `context.action` (`mg.context.action/1`): request JSON, target, branch, base, session, task, instruction hash, digest, engine.
- `context.dispatch` (`mg.context.dispatch/1`): action id, payload hash, profile, model, mock.
- `context.result` (`mg.context.result/1`): action id, outcome stored/refused/failed, candidates[], code, requests, tokens (null = unknown).

## State (rebuilt)
interrupted (action only) -> uncertain (action + dispatch) -> stored | refused | failed (exactly one result).
Task: queued -> ready -> running (system) -> waiting_approval (held by staging) or failed (no stored result).
