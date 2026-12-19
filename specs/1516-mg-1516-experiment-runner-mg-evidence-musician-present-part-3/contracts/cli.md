# Contract: `mg_evidence fragments`

```
mg_evidence fragments mark --workspace DIR --name FILE [--unmark] [--json]
mg_evidence fragments cleanup --workspace DIR [--dry-run] [--json]
```

- mark, exit 0: the reuse list after the change. Exit 2 for a name with a separator; exit 5 `evidence.fragments.not_found`
  when marking a name that is not a file in fragments/.
- cleanup, exit 0: the report; text ends `cleanup: freed <B> bytes (<M> MiB); available <B> bytes (<M> MiB)`.
- Exit 5 `evidence.fragments.reuse_unreadable` / `evidence.fragments.record_unreadable`: nothing deleted.
- Exit 3 `evidence.io.delete`: a deletion failed (the report of what was removed so far is in the message).
