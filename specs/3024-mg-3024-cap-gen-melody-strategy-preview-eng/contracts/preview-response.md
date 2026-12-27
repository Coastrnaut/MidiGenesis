# Contract: `midigenesis preview`

- `preview STRATEGY --response [--bars N]`: prints one `mg.strategy_response/1` object; exit 0.
- `preview --response-role ROLE [--bars N]`: prints `{schema, role, strategies[]}`; enabled strategies of ROLE in id order; exit 0.
- Refused (exit 2, `cli.usage`): either option with `--out`, `--manifest` or `--param`; `--response-role` with a positional strategy.
- Unknown role: exit 5 naming the roles. Unknown or disabled strategy: the preview's existing refusal.
- Without the options: output unchanged. Offline, writes nothing.
