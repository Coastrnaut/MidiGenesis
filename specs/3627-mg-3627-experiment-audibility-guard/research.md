# Research: Experiment audibility guard (MG-3627)

## D1 What needs a receipt
- Decision: a note below the parent's minimum velocity on the same-named track (decisions 108 and 110).
- Alternatives: any velocity change (too broad: raising is always audible); absolute floor (ignores the instrument).

## D2 Who judges receipts
- Decision: MG-3608's `studio audibility check` decides per cell; the runner only applies its verdict.
- Rationale: one rule for receipts, pinned template, kit and REAPER version.

## D3 Fail closed
- Decision: no binding, a failing check run or any non-proven cell refuses the choice.
- Rationale: never credit an unproven cell.

## D4 Name the cells
- Decision: with receipts the check's cell ids and reasons; without receipts, or when the check cannot run, the note fields.
- Rationale: ledger acceptance ("refused with the cell named").

## D5 Shortlist only
- Decision: guard only shortlisted choices; ranking stays as reported.
- Rationale: only shortlisted choices can be recommended; checking every row would cost REAPER-free but unnecessary calls.

## D6 Decision 140 key map
- Decision (8408dde6b): key-map refusals use the same receipts folder; key receipts (`studio audibility check --keys`) clear proven cells.
