# Data Model: MG-1331

## AuditRecord (existing fields, changed rule)
- `pin_held`: true only when `model_reported` is true and the served id equals the pin (ok replies). Unchanged for
  unpinned runs and failed calls. Stored audits: read as written.
- `model_reported`: unchanged (MG-3798); false only on an accepted reply with no model.

## Stop reasons (part B)
- `connect.served_model_mismatch`: served id reported and not the pin.
- `connect.served_model_not_reported`: ok reply with no served id.

## Bypass-form endpoint (test data only)
- `localhost.`, `127.1`, `2130706433`, `0.0.0.0`, `[::ffff:127.0.0.1]`, `127.0.0.1.example.test`, each `http://<form>:<port>`.
