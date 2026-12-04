# Contract: citation integrity command (MG-663)

```text
python -I scripts/r6/paper/citation_integrity.py
    [--paper-dir DIR]          default <repo>/docs/lab/paper (read-only)
    [--pdf-dir DIR]...         default <repo>/docs/lab/pdf then <repo>/docs/pdf; first existing is used
    [--rule-file FILE]         default <repo>/docs/lab/paper/tools/integrate.py (must define countable)
    [--out-dir DIR]            default <repo>/out/r6/paper/citation-integrity; must not be inside --paper-dir
    [--reference-counted N]    default 366 (the brief's value; informational)
    [--json]                   also print the JSON report on stdout
```

Writes `<out-dir>/citation-integrity.json` and `<out-dir>/citation-integrity.md`; nothing else.

stdout always ends with one line: `citation-integrity: <pass|fail> recount <pass|fail> cache_hashes <pass|fail|absent>
keys <pass|fail>`.

| Exit | Meaning (R6-061 table) |
|---|---|
| 0 | check ran; verdict in `result.outcome` (`pass` or `fail`) |
| 1 | internal error (bug) |
| 2 | usage (bad option, out dir inside the paper dir) |
| 3 | io (missing or unreadable input or rule file) |
| 4 | parse (malformed JSON input, rule file without `countable`) |

Network: none. Provider: none. Cost: 0 USD.
