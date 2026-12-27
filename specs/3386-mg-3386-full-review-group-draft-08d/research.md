# Research: MG-3386

## R1 Where to check
- Decision: in `cellStates`, the single reader used by status, watch, interleave and the studio's factory page.
- Rationale: every reader then sees the same state; no reader keeps its own rule.
- Alternatives: only in `factory status` (the watch and the page would still show the cell as replied).

## R2 What counts as the output of a reply
- Decision: `reply.txt` with the record's `reply_sha256`. `joined.txt` is derived from the turns and is not checked.
- Alternatives: also the posted `song.mid` (already MG-3031's take history).

## R3 Reopen and resend
- Decision: no code change; `run` sends only cells with no attempt (factory_run.cpp work list), so incomplete and
  uncertain cells are never sent again. A test case proves it with the scripted mock's send count.
