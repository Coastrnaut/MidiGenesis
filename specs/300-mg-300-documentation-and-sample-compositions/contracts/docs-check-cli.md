# Contract: `scripts/docs_check.py`

```text
python -I scripts/docs_check.py --midigenesis EXE [--mcp EXE] [--metric-tool EXE] [--root DIR] [--only SECTION,...]
                                [--write-samples]
```

- `--root`: repository root (default: the checker's parent directory).
- `--only`: subset of `examples,counts,generated,models,links,samples` (default all).
- `--write-samples`: regenerate `docs/samples/*.mid` and rewrite hashes in `samples.json` (maintainer action; never used by tests).
- Output: one line per defect `<CLASS> <file>:<line> <detail>`, then summary
  `docs check: B blocks/C commands verified, K count markers, G generated pages, S samples, L links; D defects`.
- Exit: 0 clean, 1 defects, 2 usage error or required tool missing.
- No network; subprocesses get argument lists (no shell), a 120 s timeout each, cwd = scratch dir.

## Markdown syntax

````text
```console mg-verify
$ midigenesis generate --preset ambient --form a:8 --seed 7 --out a.mid
wrote a.mid bars=8 ...
$ midigenesis validate missing.mid
[exit 3]
```
````

Count marker: `<!--count:strategies-->292`.
