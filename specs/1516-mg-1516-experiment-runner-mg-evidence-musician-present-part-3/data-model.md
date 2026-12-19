# Data model: Cleanup space report keeps reuse fragments (MG-1516)

### Reuse list `mg.evidence.reuse/1` (`DIR/fragments/reuse.json`)

| Field | Type | Rule |
|---|---|---|
| schema | text | `mg.evidence.reuse/1` |
| keep | list of text | fragment names, sorted, unique, no path separator |

### Cleanup report `mg.evidence.fragments_cleanup/1`

removed [{name, bytes}], freed_bytes, kept_reuse [names], kept_recorded [names], skipped [names], missing_marked [names],
dry_run, available_bytes.
