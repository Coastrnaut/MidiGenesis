# Quickstart: MG-2082

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0484a\.|evidence\.history_)"
```

- `backlog.cap_0484a.ac01_revision_history_tamper_evident`: plants title 001 (original, step, final) and title 002;
  intact verify; in-place body edit of the step (step digest_mismatch, final ancestor_broken); renamed edit (final
  parent_missing); artifact edit (artifact_changed); title filter.
- `evidence.history_prov`: export of 001 has 3 revision entities, their artifacts, 2 derivations, hadMember per
  (revision, artifact), byte-identical twice, `--out` written; export of a tampered store refused with no file.
