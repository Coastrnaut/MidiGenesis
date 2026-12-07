# Data model: Evidence C02-R2

Base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C02-R2** (`reasons[1]` in `lit/C02.json`): links[], contrary[], argument_note (4 sentences or fewer);
  other fields unchanged.
- **Merged link**: all scout fields, plus `revision: 3`, `merged_from: "scout-music"`, and a `verification` block
  {identity_source, identity_ok, sha256_ok, locator_read, notes}. The `entailment` names the supported part of the
  reason (controllable and measurable recurrence, or the named-operations contrast).
- **Merged contrary entry**: work_key, title, locator, finding, `bearing` (how it limits the reason), plus the full
  scout fields kept, `revision: 3`, `merged_from`, `verification`.
- **Screening row / search-log line**: as in the worker brief; claim_reason C02-R2.

States: candidate → verified → merged (link or contrary; awaiting re-review) | dropped (logged).
