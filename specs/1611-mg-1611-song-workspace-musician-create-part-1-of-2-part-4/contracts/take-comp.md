# Contract: take comping

- `TakeComp::start(service, target, takes)`: reads only. Errors: `ws.comp.takes` (fewer than 2 or more than 8),
  `ws.comp.take` (unknown, archived, repeated or equal to the target), snapshot errors.
- `pick(take, track, startBar, bars)`: replaces the comp's unlocked notes of `track` starting in the range by the take's
  notes starting there (new note ids; locked comp notes stay). Errors: `ws.comp.take`, `ws.comp.track` (missing in the take
  or the comp), `ws.comp.range` (startBar < 0, bars outside 1..1024). Refusal leaves the comp unchanged.
- `edit(song)`: the comp becomes `song`.
- `contentKey()`: `contentHash(BlobKind::Score, toJson(comp).dump())`.
- `audition(transport, seconds)`: `transport.claim(CandidateAudition, "comp", contentKey(), seconds)` then `play()`; on
  success the key is recorded as auditioned. Transport errors are returned and nothing is recorded.
- `accept(bridge, label)`: `ws.comp.not_auditioned` unless the recorded key equals `contentKey()`; `ws.comp.noop` when the
  comp equals the start head; `ws.bridge.branch` when the bridge is on another branch; otherwise one manual_edit version
  by the person with base token = start head token and reason "comp: <label> (takes ...)". Service refusals store nothing.

Test: `backlog.cap_0223.ac04_comp_takes_then_accept` prints `take_comp_check: OK`.
