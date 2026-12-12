# Implement start record

- Base: main a1369a447 (2026-12-12), group branch `feat/mg-1112-1122-docs-moves` (F43, cleanup lane), slot 7.
- Start condition "after the experiments end" is met: research ruling section 175 (`docs/lab/research-review-audit/rulings-2026-12-10.md`
  on research/paper at ee87bc88f, 2026-12-12 afternoon) gives the end-of-evidence verdict ("the last evidence line has
  ended"), after the owner's early end of the experiments ~13:20 EST (deviation item 66, main 4b82dbc2a,
  `docs/lab/paper/v2/closing-records-2026-12-12.md`).
- Predecessors that are not yet recorded pass on main (MG-1099, and where listed MG-1018, MG-1053, MG-1086, MG-1087,
  MG-1113) are not blockers under the slot rules: disjoint files, divergence noted here; the lead records them on a
  later gate.
- Records, registration files (`tools/ledger/repath.cpp` list), deviation records, frozen records, evidence and holdout
  paths are not touched. Gated spec text is not edited; this file is the start note.

## Implementation notes (slot-7, 2026-12-12)

- Analyze fix: the spec named tests/r6/r7/reproduce_check.py, which MG-1083c3 converted to tests/r6/r7/repro_harness.cpp
  (`--case tracks`). The spec, plan and tasks now name the C++ harness. No requirement changed.
- Pin: commit 01c45bfe0c1d2ee1a04839363761638f4f4ab3c5 (last change of the file), sha256 5291a33c... of the committed bytes.
- Base values of `rules.sha256`: `null` on the planted dev root (it held no rules file). On a repository root the old code
  hashed the working copy: 5291a33c... with LF line ends, e3bdca73... on a Windows checkout that stores CRLF. The pin gives
  the committed-bytes value on every platform, so the Linux and macOS value is unchanged and the Windows CRLF value is
  replaced. Recorded track documents keep their old value and schema id v1.
- A root without the pinned commit (a planted root, a shallow clone) needs `--rules-file FILE` with the same bytes.
