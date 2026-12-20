# Data model: MG-1743

- **Evidence-build record** (existing, `midigenesis.r6.evidence_build.v1`): fields read here `bin_root` (string,
  non-empty; absolute, or relative to the record's folder for an outside record) and `source_commit` (40-hex string,
  must equal HEAD). Schema unchanged.
- **PreflightOptions.evidenceRecord** (optional path): set from `--evidence-record`; exclusive with `cleanroomRecord`.
- States: not given → existing behaviour; given → validated (inside-root, readable, fields, bin-root agreement, freeze
  head) → registered checks as today.
