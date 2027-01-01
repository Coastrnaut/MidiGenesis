# Research: MG-4782

## R1 Where the check goes
- Decision: in `cmdWriteManifest`, before any write, dry runs included.
- Rationale: one refusal before anything changes; same code as the dev-folder refusal.
- Alternatives: check only at the manifest write (rejected: the dev files would already be written).
