# Contract: mg_evidence claims and tables (MG-911)

```
mg_evidence claims holm [--root DIR] [--out DIR] [--json]
mg_evidence claims table [--root DIR] [--out DIR] [--json]
mg_evidence tables render [--root DIR] [--out DIR] [--family-table FILE] [--json]
mg_evidence tables drift [--root DIR] [--manuscript FILE] [--tables DIR] [--json]
```

- Envelope and exit table: G1's. Results: claims holm `{outcome: family_table_written, families, round_level_m}`;
  claims table `{outcome: claim_table_written, reasons, round_level: {count, threshold, met}}`; tables render
  `{numbers, outcome: tables_written, tables}`; tables drift: the drift report. Schemas under docs/cli/schema/
  (evidence-claims-holm, -claims-table, -tables-render, -tables-drift).
- Refusals (Python parity, message text equal): experiments file missing 3; rules/frozen missing or rules hash
  differs 5; results registry problem 5; family-table.json missing 3, other rules 5; table-spec folder missing or
  empty 3, invalid spec 5; family table p_raw differs 5; output under docs/lab/paper 2; manuscript or tables folder
  missing 3; table or number without fragment 3; write failure 3.
- Defaults: root the current directory; out `<root>/docs/lab/engineering/rounds/round6/evidence-release`
  (tables: `.../tables`), family table `.../family-table.json`, manuscript `<root>/docs/lab/paper/manuscript.md`.
- Never written: multiplicity_registry.json, frozen.json, claim-table rules, experiments file, inventory, results,
  manuscript.
