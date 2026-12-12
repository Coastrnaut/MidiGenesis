# Data model: MG-1222

- **Plan** (`mg.evidence.analysis_units/1`): `schema`, `units[]` {`name` unique, `arm`, `backend` api|cli, `cells[]`
  non-empty of `<cell_id>#<attempt>`}, optional `excluded[]` {`cell`, `reason` non-empty}.
- **Defect**: {`code`, `unit` (or empty), `cell` (or empty), `message`} in plan order.
- **Report** (`mg.evidence.backend_check_report/1`): `result` pass|fail, `defects[]`, `arms` {arm: {api: n, cli: n}},
  `counts` {cells, api, cli, excluded, mock_cells, switched_cells}.
