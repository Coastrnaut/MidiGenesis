# Research: MG-2721

## R1 Which MG-828 half is Qt-free
Decision: the journey's step 1 is the offer half (withdraw restores the pre-flow snapshot). The explanation sentence is in
qt/local_detect.h and is covered by gui.r6_connect_local_not_ready_explained; it moves to MG-2721-gui.
Alternative: link Qt into the journey (rejected: mg_core tests stay Qt-free and run in the core presets).

## R2 Step order and shared state
1 offer (MG-828) -> 2 import markers and key change into the song (MG-830) -> 3 two tracks named Piano, lock the second by
id (MG-829) -> 4 validate one plan via `midigenesis` and ws_mcp, compare (ok, {code, severity, line}) (MG-831) -> 5 scripted slow
provider: cancel request 1, request 2 answered (MG-832) -> 6 priced scripted provider: a request over the session cost
limit refused before send, sent requests journalled (MG-833) -> 7 draft created, person edits main (unlocked Piano), draft
promoted with main edit kept, offline-engine approval author recorded (MG-834). End: locked track equal in every value and in
the bytes of its JSON.

## R3 Plants (each must fail at its own step)
- P1 offer: `withdraw` skipped, the cancelled flow leaves mode `accepted` (MG-828 reverted).
- P2 markers dropped on import (pre-MG-830 reader behaviour simulated by stripping the marker meta events before the check reads them).
- P3 lock by name: the plant locks by the name "Piano", so the first Piano edit is refused.
- P4 parity: the tool gets the plan with one empty line before it, so it reads another text than the command (changed 2026-12-31; before,
  the lines of its result were shifted).
- P5 cancel: the cancel is applied to the provider object instead of the request, so request 2 is not answered.
- P6 spend: the limit check is bypassed, the scripted provider records one send over the limit.
- P7 promote: the draft head replaces main (fast-forward forced), the main edit is lost.
Decision: plants act on the journey's own calls and inputs, never on a result that a step has read (a self-test of the check); product code
gets no plant hooks.

## R4 Executables
Reuse the MG-831 argument convention: `rp178_journey_check <ws_mcp> <ws> <midigenesis> <corpus> <workdir> [--plant P]` (changed 2026-12-31).
