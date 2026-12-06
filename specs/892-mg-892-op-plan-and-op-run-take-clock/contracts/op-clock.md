# Contract: `--clock` on `op plan` and `op run`

```
studio.py op plan <entry> --dev-bin DIR [--clock T] --session NAME [--sessions DIR] [--root DIR]
studio.py op run [--bin-root DIR] [--clock T] --session NAME [--sessions DIR] [--root DIR]
```

| Case | Exit | Result |
|---|---|---|
| valid T | as before | runner argv carries `--clock T`; runner wall-clock fields = T |
| no `--clock` | as before | argv and outputs unchanged |
| invalid T | 5 | `{"ok": false, "error": {"code": "op.validation.clock", "message": "field clock: ..."}}`; no session created or appended, no child started |
| `--clock` without value | 2 | `op.usage.missing_value` |
