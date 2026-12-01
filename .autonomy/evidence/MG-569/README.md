# MG-569 Owner walkthrough protocol - evidence

Worktree agent run, 2026-12-01, on the branch after MG-568 (based on 04673b17). Research/design feature: no C++ or
product change, so no native build beyond registering the two CTest checks (the Release tree was reconfigured). The
owner walkthrough and audition are owner-only real validation: not performed, not claimed; every item is pending and
no owner feedback has been given.

Built:
- `docs/round3/evaluation/owner-walkthrough.md`: one-page entry point (113 lines): before you start; Part A personal
  audition AU1..AU5 (W8 refined; candidate/current audition in the composer workbench because the MG-500 A/B panel is
  not in the windows; optional DAW import and MIDI device); Part B US1..US6 -> MG-315 W1..W6 (US6 keeps the existing
  consent, budget and privacy rules); Part C AC1..AC4 -> MG-568 KB1, MG-540 NR1..NR5 and HC1..HC3, FP1; Part D HW1..HW3
  -> `scripts/owner/*.ps1` via `docs/guides/owner-validation.md`; time estimates (labelled estimates); record form;
  owner feedback section (empty-state sentence; entries need a date and a source); forbidden claims; evidence status.
- `scripts/owner_walkthrough_check.py` (+ `--self-test`, 15 planted defect classes); CTest
  `governance.owner_walkthrough`, `governance.owner_walkthrough_negative`.
- Links from `protocol.md` and
  `records/README.md`; research note `docs/round3/research/mg-569-owner-walkthrough-protocol.md` (no new source; the
  feature-map rationale is added with the MG-570 register update).

Files:
- `red-phase.log`: the checker before the checklist existed (exit 2).
- `checkers.log`: owner_walkthrough_check OK (18 items, 0 feedback entries), self-test 15/15, owner_scripts_check,
  evaluation_protocol_check and accessibility_claims_check OK.
- The `^(governance|docs)\.` CTest suite with these checks registered is in `.autonomy/evidence/MG-570/ctest-governance-docs.log`
  (same worktree state plus MG-570).

Changed during implementation: a pointer paragraph added to `docs/guides/owner-validation.md` made
`governance.final_reconcile` fail ("MG-299: real-validation evidence digest mismatch"), because that guide is recorded
real-validation evidence with a SHA-256 in the ledger. The edit was reverted; the checklist links to the guide and the
checker requires that link. The lead may add the reverse pointer when re-recording MG-299's evidence digest.

Pending (owner): AU1..AU5, US1..US6, AC1..AC4, HW1..HW3; owner feedback.
