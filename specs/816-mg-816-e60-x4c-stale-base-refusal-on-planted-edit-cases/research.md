# Research: E60

- Decision: workspaces from `midigenesis_ws import SONG --into DIR --format mgl --seed 20261203`. Rationale: the studio
  catalog documents this as the setup for a {project}; no studio command creates a workspace. Alternative:
  `midigenesis_ws create` plus an import (two setup calls, same result).
- Decision: edits via `studio edit apply --ops FILE --base-revision REV` with `[{"op":"modify","note":ID,"velocity":V}]`.
  Rationale: probed on the slot build: a fresh base commits (exit 0); a stale base exits 7 with `ws.service.stale` for
  both a disjoint and a conflicting note. Alternative: `studio do` (no base-revision argument on this build).
- Decision: velocity edits on unlocked notes of unlocked tracks. Rationale: never touch locks (E06's question).
- Decision: case order frozen in cases.json and checked against its generator before the run.
