# Data model: MG-908

All shapes are the Python ones, reproduced byte for byte:

- **Check result** `midigenesis.r6.evidence_check.v1`: {schema, outcome, entries, preregistered, problems,
  entry_hash_mismatch}.
- **Registry** `midigenesis.r6.evidence_registry.v1`: {schema, note, experiments_sha256, entries[{id, r6, feature,
  cost, entry_sha256, runner, studio_steps, inputs, outputs, depends_on, depends_reason}]}.
- **Order result**: {order: [Exx...]}.
- **Reuse result**: {entries: [{id, key | null, why, reusable, detail}]}. `key` holds the REUSE_KEY fields.
- **Selfcheck document** `midigenesis.r6.selfcheck.v1`: {schema, phase, mode, checks[{phase, check, status, detail,
  observed?}], outcome}.
- **Transcript verdict**: {outcome, step, records?, head?, reason?, field?}.
