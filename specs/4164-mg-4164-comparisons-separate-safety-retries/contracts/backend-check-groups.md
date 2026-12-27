# Contract: safety stop groups in `mg_evidence backend-check` (MG-4164, extends MG-1221 and MG-1222)

Cell record: optional `safety_stop_group` = `answered_after_safety_stop` | `safety_stop_unknown`; another value is refused, exit 7
`backend_fields.safety_stop_group`. The `backend-fields` report is unchanged.

Plan unit: optional `safety_stop_group` = `included`; another value exit 7 `backend_check.plan`.

New rule, checked for every unit after its existing rules (also after `pooled`): `backend_check.safety_pooled` when the unit holds cells with the mark and cells
without it and does not say `included`. Report (`mg.evidence.backend_check_report/1`), only when any cell record has the mark:
`safety_stop_groups` {unit: {answered_after_safety_stop, safety_stop_unknown, included}} and `counts.answered_after_safety_stop`,
`counts.safety_stop_unknown`. Without any mark the report, the result and the printed line are byte for byte MG-1222's.
