# Research: MG-5369

## R1. Where the record is lost

`selfcheck()` in tools/evidence/selfcheck.cpp writes selfcheck.json at its end, whatever was there. The check of the programs
writes selfcheck-probe.json before that. `run-all` calls the two checks itself and writes its own selfcheck.json.

- **Decision**: decide in `selfcheck()`, before the checks. `run-all` doesn't come through there, so it stays as it is (FR-006).

## R2. Do it without saving, or refuse?

- **Decision**: without saving.
- **Rationale**: without its two writes a check only looks, so a refusal would protect nothing more and would take a useful look away.
  Somebody with development programs, or none, can still check a registered run's results.
- **Not a reason**: the old programs `r6_selfcheck_preflight` and `r6_selfcheck_postflight` (SPR-009, SPO-003, SPO-004) check registered folders in this way too,
  but CTest doesn't register them any more; only their sources are left.
- **Alternatives considered**: refusing with exit 7 as MG-5366 does (there the resume removes work, so it can't go on);
  another file name (it would be an undeclared file of the run folder, which the check itself reports).

## R3. How a registered record is known

- **Decision**: by its own field `mode`: `registered` is kept; `dev` and `none` may be replaced; anything else is kept (FR-002).
- **Rationale**: every version of the command and of `run-all` writes that field. The folder's other marks (MG-5366) aren't needed:
  when the record says `dev`, a registered one is no longer there to be saved.

## R4. A folder without a record

- A registered run that was stopped before its summary has at most an observation. `run-all --resume` writes both files again,
  so nothing is lost (spec, Edge Cases).
