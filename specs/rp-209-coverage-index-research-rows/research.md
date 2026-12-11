# Research: RP-209

## D1. Red-team family
- Decision: `RT:b101-<row>` (32), `RT:b82-<row>` (10), `RT:b89-<row>` (6), `RT:note-n1`, `RT:note-n2`; disposition
  code RP (kept as research work under RP-196); acceptance = b103 part 1 §3.2 closure evidence; predecessors RP-190.
- Rationale: one row per tracked line (steer §7: 50 lines); distinct prefix so the check can count the family.
- Alternatives: fold into RP-196's single row (rejected: steer counts 50 lines).

## D2. New RP rows
- Decision: import `build_rp` from b104-make-tsv.py and keep rows whose id is not in the base index.
- Rationale: identical rule to the 181 existing RP rows (VFY for done, A otherwise; predecessors from ledger blockers).

## D3. Refreshed rows
- REG:L-07: canonical "RP-190 (allocated 2026-12-10, pending)", disposition VFY for the allocation itself (owner 18:05
  "Draft and bind tonight"), evidence V <ledger commit>.
- R19-37: canonical "MG-1099 + RP-194 (research record-survival review)", other fields kept.

## D4. 281 + 50 mapping
- Research families R19 (40) and REG (102) = 142 of 281; 139 (64 + 10 + 26 + 7 + 32) belong to lead families not in
  the index; RP (ledger) is outside the 281; RT = the 50.
