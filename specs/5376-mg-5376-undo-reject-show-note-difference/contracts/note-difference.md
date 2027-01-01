# Contract: the field `note_difference` (MG-5376)

`studio revision show --revision ID` (only for a version whose `operation` is `undo` or `redo`) and `studio proposals reject ID`.

```text
{"action": "undo" | "redo" | "reject", "before": REVISION, "after": REVISION, "applied": true | false,
 "added": [NOTE], "removed": [NOTE], "changed": [NOTE]}            note ids, ascending
{"action": ..., "error": {"code": CODE, "message": TEXT}}          a version can't be read
```

- undo, redo: `after` is the shown version, `before` its first parent; `applied` true.
- reject: `before` is the version the proposal was made on (its stored record), `after` its candidate; `applied` false.
- The exit code never depends on the field.
