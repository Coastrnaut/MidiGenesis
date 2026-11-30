# Data model: MG-293 Composer workbench

| Entity | Fields | Rules |
|---|---|---|
| Stored plan | `metadata["mgl.plan"]` canonical MGL text | Absent = "no plan"; parse failure = diagnostics, proposals disabled |
| Fingerprint | `r1-<sha256>` (MG-159 revision) or `r1-noplan-<sha256>` | Equal fingerprints = identical plan and piece |
| Lock digest | SHA-256 of JSON: locked tracks (full), locked notes per track (id, start, duration, pitch, velocity, channel), locked chords (full), locked sections, plan harmony lock ranges with their chords | Must be equal before/after approval |
| Proposal | id `p<n>`, role, title, rationale, provenance (label), transaction (base revision, ops) | <= 8 per generation; ops target unlocked material only |
| Preview | ok, proposalId, txDigest, beforeRevision, afterRevision, diff, candidate, critic(current), critic(candidate), diagnostics | Valid for approval iff ok, before == current fingerprint, txDigest == proposal digest |
| OpRevision | opIndex, remove, bar, chords, velocityOffset, transpose, program, mute, seed | Field must fit the op kind (else `workbench.revise.not_applicable`); range checks as MG-159 |
| Approval | one undo step labelled `Approve <role>: <title>` | Composition after = preview.candidate |

State transitions (per selected proposal): Generated → (Compare) Previewed-ok | Previewed-refused → (Revise) Generated →
(Approve, only from Previewed-ok and not stale) Applied. Any document change makes Previewed-ok stale.
