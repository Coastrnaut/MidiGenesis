# Contract: `mg_evidence op` (MG-956)

```
mg_evidence op plan Exx --session NAME --dev-bin DIR [--sessions DIR] [--root DIR] [--clock T]
mg_evidence op run --session NAME [--bin-root DIR] [--sessions DIR] [--root DIR] [--clock T]
mg_evidence op studio <words...> [studio options...] --session NAME [--bin DIR] [--program P] [--expect N]...
mg_evidence op status --session NAME [--sessions DIR] [--root DIR]
```

Arguments, outputs and codes equal `python -I scripts/experiments/studio.py op <verb> ...`. stdout: one
mg.r6.operator/0 document (sorted keys, ", " and ": " separators, ASCII escapes, LF). stderr: `error: <message>` on a
refusal, `internal error: <type>: <text>` on an internal error. Declared differences (research.md R7): studio.py
prints CRLF line ends on Windows, the internal-error type name differs, and `op client-api` is not ported
(op.usage.unknown_verb).

| Exit | Key | Codes (examples) |
|---|---|---|
| 0 | ok | verdicts completed, step_unexpected_exit |
| 1 | internal | op.internal |
| 2 | usage | op.usage.verb, op.usage.unknown_verb, op.usage.unknown_option, op.usage.missing_value, op.usage.missing_session, op.usage.entry, op.usage.missing_bin, op.usage.positional, op.usage.unknown_request, op.usage.expect |
| 3 | io | op.io.no_session, op.io.no_binary, op.io.catalog |
| 5 | validation | op.validation.session, op.validation.clock, op.validation.params, op.validation.secret_like |
| 7 | refused | op.refused.session_exists, op.refused.no_plan |

Secret-like message: `argument N looks like a credential; nothing was started and its value was not recorded`, N the
index in the words starting at `op` = 0.
