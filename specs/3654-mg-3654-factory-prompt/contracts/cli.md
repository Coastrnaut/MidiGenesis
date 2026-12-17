# CLI contract: MG-3654

```text
midigenesis factory sheets
midigenesis factory prompt --sheet ID@VER|FILE.json --brief BRIEF.json|POOL.json [--number N] [--out-dir DIR]
```

- `sheets` prints one line per built-in sheet: `ID@VER  dialect  chart N  placement  sha256`.
- `prompt` prints the manifest JSON on stdout. With `--out-dir`, it writes system.txt, user.txt and prompt.json. The folder must be absent or empty; otherwise it is refused with `[factory.exists]`, exit 5.
- Errors print `error: [code] message`.

| Exit | Meaning |
|------|---------|
| 0 | ok |
| 2 | usage, including a pool given without `--number` |
| 3 | I/O |
| 4 | parse |
| 5 | validation: `factory.sheet_dialect`, `factory.sheet_slot`, `factory.sheet_profile`, `factory.sheet_too_long`, `factory.sheet_schema`, `factory.brief_range`, `factory.exists` |
