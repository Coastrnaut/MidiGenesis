# Research: MG-1181

## R1. Mechanical versus hand-listed obligations

- **Decision**: FR and SC ids are found mechanically (lines starting `- **FR-` or `- **SC-` in spec.md); limitations,
  qualifications and negative results are listed by the auditor and covered by the signature statement.
- **Rationale**: FR/SC lines have a fixed form in every Spec Kit spec; the other kinds are prose and cannot be found
  reliably without judgement, which is the auditor's job (AC-030).
- **Alternatives**: hand-listing everything (rejected: the most common loss, a dropped FR, would go unchecked).

## R2. Reading retired spec.md

- **Decision**: before a folder retires, read spec.md from the tree; once its catalog rows exist, the driver obtains the
  bytes with MG-1180's `spec-archive resolve` and passes them to the checker as a file.
- **Rationale**: keeps the checker free of Git calls and reuses the byte-exact resolver.

## R3. Who is a writer

- **Decision**: union of the wave's writers file (`tests/fixtures/wave_audits/<wave-id>.writers`), MG-1125 `approvals.tsv` owner and approver columns, and the
  approvals field of MG-1180 catalog rows. Session names compare as exact strings after trimming spaces.
- **Rationale**: git author identity is the same person for every session, so sessions must be named in the records.

## R4. Detecting a changed wave after signing

- **Decision**: the signature carries the SHA-256 of the wave list's bytes (line ends as stored); any change fails.

## R5. Where the audit files live

- **Decision**: `tests/fixtures/wave_audits/`, beside MG-1125's `tests/fixtures/r8_waves/`; plain TSV, no README (the
  folder adds no document to MG-1126's count).
