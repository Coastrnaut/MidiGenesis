# Contract: source register validator CLI

```text
python -I scripts/source_register_check.py [--register PATH] [--markdown PATH] [--format text|json] [--strict]
```

- Defaults (engineering port): `--register docs/lab/engineering/research/register`, `--markdown docs/lab/engineering/research/source-register.md` when neither is given. (The prototype `docs/lab/eng-support/tools/rp174_validate.py` requires at least one and adds `--self-test`.)
- A single file (legacy `sources.json`, or the JSON Lines alternative) is accepted by content detection during the transition.
- Output (text): one line per finding `<SEVERITY> <rule>: <detail>`, then `source register: <E> errors, <W> warnings`.
- Output (json): `{"errors": E, "warnings": W, "findings": [{"severity", "rule", "detail"}]}`.
- Exit codes: 0 no errors (warnings allowed unless `--strict`); 1 at least one error, or a warning with `--strict`; 2 usage or I/O error (message on stderr starting `ERROR usage:` or `ERROR io:`).
- CTest: `governance.source_register_duplicates` runs the command with defaults, LABELS governance, no `--strict`.
- Rule table and exact messages: `docs/lab/eng-support/source-register-validator-spec.md` section "Rules and messages".
