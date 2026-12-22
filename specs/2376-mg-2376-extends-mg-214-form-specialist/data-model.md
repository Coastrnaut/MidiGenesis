# Data model: MG-2376

- **SectionRequest.themeReturn** (optional string, <= 64 chars): label of an earlier requested section. Absent: old
  route, no item.
- **Theme-return result** (internal): `met` bool, `source` track name, `carrier` track name, `similarity` double
  (4 decimals, -1 unknown), `exact` bool, `reason` ("no pitched notes" when the target has none).
- **FormDevice::Open** (name `open`): request fields `section` (target); `reference`, `track`, `strategies` must be
  empty (else `orch.form.bad_request`). Candidate: `device` "open", `strategy` "half_cadence", `kind` PlanRevision,
  `similarity` -1, `score` 1, `id` `form-1-open-s<seed>`, rationale names the dropped and the new chord.
- **FormReview JSON** gains `metrics_label` (string, fixed text). No other field changes.
