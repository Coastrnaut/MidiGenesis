# Research: MG-610 Round 4 integration and reconciliation

No external research is required: this feature reconciles the repository's own records. Decisions below were taken
from the existing tools (MG-301, MG-571, MG-580, MG-581, MG-582) and the Round 4 plan.

## D1 One reconciliation authority

- Decision: extend `scripts/final_reconcile.py` with a `round4` section instead of a new script.
- Rationale: MG-580 already reconciles MG-001..MG-611 (Round 4 declaration plus the MG-611 amendment); a second tool
  would duplicate R1..R12 and could disagree.
- Alternatives: separate `round4_reconcile.py` (rejected: duplicated authority); readiness-only summary (rejected: the
  readiness report is about release areas, not ID reconciliation).

## D2 Owner checks mapped to ledger sub-gates

- Decision: a fixed table of ten owner checks, each with the ledger IDs whose real-validation sub-gates track it; the
  derived state is `pass` only when every mapped sub-gate is `pass` (or `not_applicable` with a note), otherwise
  `owner-pending`; a check without a mapped sub-gate (Ableton manual import) is always `owner-pending`.
- Mapping: NR-R4, HC-R4, AX-R4 -> MG-608 (rows in `docs/round4/accessibility-gate.md`); screenshot visual review ->
  MG-609; listening -> MG-092, MG-127, MG-294; MIDI device -> MG-521, MG-523; GPU console -> MG-429; clean VM ->
  MG-123, MG-299, MG-579; power cut -> MG-351; Ableton manual import -> none (MG-295 note says the Ableton Live 12 owner
  check is separate).
- Rationale: the ledger is the single source of state; documents only cite it.
- Alternatives: parse the accessibility gate table rows (rejected: second source of truth that the MG-608 checker
  already enforces as pending).

## D3 Completion semantics unchanged

- Decision: the overall result keeps the MG-580 rule (complete when every feature passes except the owner holds MG-010
  and MG-135, with no integrity error). The Round 4 result applies the same rule to MG-582..last.
- Rationale: current live state gives "incomplete" (MG-607, MG-609, MG-610 pending), which is what the lead expects.

## D4 Readiness Round 4 area

- Decision: append an area `round4` (MG-582..last Round 4 ID, owner sub-gates MG-607, MG-608, MG-609) only when the
  ledger declares `round4`; the member list includes recorded amendments (MG-611).
- Rationale: fixtures and older ledgers without Round 4 stay unchanged (no RR1 errors).

## D5 Handoff

- Decision: new `docs/round4/handoff.md` with the Round 3 handoff's sections plus "## What changed in Round 4" and
  "## Real-run results"; `handoff_check.py` checks both handoffs; Round 4 rules: H10 open work covers every not-passed
  Round 4 ID; H11 owner actions cover every pending Round 4 real sub-gate and the ten owner check keys; H12 the Round 3
  handoff links the Round 4 handoff and a checkpoint links it with the first resume command.
- Rationale: keeps the Round 3 record intact while making the next session's entry point checked.
