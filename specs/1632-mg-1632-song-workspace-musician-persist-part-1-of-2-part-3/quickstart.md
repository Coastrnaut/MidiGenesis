# Quickstart: Escape keeps the recovery journal

From the slot root, after building `mg_studio_tests` (agent-ninja-release preset, through the build token):

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0228\.ac03_|test_recovery_journal_kept$|test_studio$|test_studio_recovery$)" --timeout 900
```

Expected: all pass. `test_recovery_journal_kept` checks: Escape at the offer keeps the journal byte for byte and the next
offer appears again; close button the same; Discard then Escape keeps it; Discard then Enter keeps it; Discard then
Discard deletes it; the session after Keep autosaves to `recovery-2.mgj` and leaves the kept file unchanged; Escape at
the workspace recovery question opens read-only and leaves the database bytes unchanged.
