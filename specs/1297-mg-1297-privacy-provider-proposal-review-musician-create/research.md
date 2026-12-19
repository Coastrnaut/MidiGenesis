# Research: MG-1297

- Decision: reuse `saveRevisionRequest` for the new request. Rationale: same validation, correction-first saving and
  payload hash; no second write path. Alternative: a separate "draft" record kind - rejected (duplicates MG-505 rules).
- Decision: optional `revises` record field, omitted when empty. Rationale: old records and the MG-505 fixtures stay
  byte-identical; schema stays mg.revision.request/1 because readers ignore unknown keys and the field is optional.
- Decision: revisable states are failed and refused only. Rationale: saved requests can be edited by sending a new one,
  uncertain ones may have been charged (MG-505 no-resend), stored ones have a child.
- Decision: independent counter = dispatch events counted from the store's event log + a counting scripted mock in the
  check. Rationale: neither reads the feature's view (`dispatches`).
