# Contract: mg_evidence backend-check (MG-1222)

`mg_evidence backend-check --cells CELLS.jsonl --analysis PLAN.json [--out REPORT.json] [--json]`

Order: (1) cells through the MG-1221 contract (exit 7 `backend_fields.*`, no report); (2) plan shape (exit 7
`backend_check.plan`, no report); (3) rules over units in plan order, then unassigned cells in cell-file order:

| Code | Rule |
|---|---|
| `backend_check.unknown_cell` | a reference names no cell record |
| `backend_check.cell_twice` | a cell is placed twice (units or excluded) |
| `backend_check.pooled` | a unit holds both backends (owner Q5) |
| `backend_check.declared_mismatch` | a unit's declared backend differs from one of its cells |
| `backend_check.arm_shared` | one arm name used by an API unit and a CLI unit |
| `backend_check.cell_unassigned` | a cell record in no unit and not excluded |

Exit 0 `backend-check: pass units=U cells=N api=A cli=C switched=S`; exit 5 `backend-check: fail D defect(s)` with the
first defect's code as the error code and the report written when `--out` is given. Report schema
`mg.evidence.backend_check_report/1` (data-model.md), canonical bytes.
