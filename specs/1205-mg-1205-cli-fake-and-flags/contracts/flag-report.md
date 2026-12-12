# Contract: flag report JSON (schema `mg.claude_cli.flag_report/1`)

```json
{"schema":"mg.claude_cli.flag_report/1","ok":true,"mock":true,"version_text":"0.0.0-fake (Claude Code fake)",
 "flags":[{"flag":"--print","class":"required","present":true,"purpose":"..."}],
 "missing_required":[]}
```

- `ok` is false exactly when `missing_required` is not empty.
- Rows are in flag-table order; `class` is `required`, `optional` or `forbidden`.
- A forbidden flag never makes `ok` false and is never passed by the invoker.
