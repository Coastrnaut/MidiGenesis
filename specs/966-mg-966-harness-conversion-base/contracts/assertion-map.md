# Contract: assertion-map format

```text
old: tests/scripts/<file>.py assertions: <n> new: tests/<area>/<file>.cpp
guard: old=<if() condition or none> new=<if() condition or none>
| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 42 | "ws_cli_check: export missing" | export | WSCLI-001 | exact |
```

- `<n>` is the count of old assertion sites, counted by the group with the rule stated under the header (for example
  every `fail(`, `assert`, `self.assert*`, `errors.append(` and `check(` site).
- kind `exact` copies the condition and message; `equivalent` must say in the row what differs (T3 files allow exact only).
- Each new id appears exactly once as a string literal in the new source (the `Report::check` id).
- `group` names the assertion group (one behaviour of the subject); the mutation case file has at least one
  inverted-condition case per group, named `<group>-inv-<n>`.
