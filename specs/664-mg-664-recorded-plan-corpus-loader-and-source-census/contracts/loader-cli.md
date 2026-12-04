# Contract: corpus loader (library and CLI)

## Library (import from Round 6 scripts)

- `load(root=None, sources_path=None) -> Corpus`; raises `UnknownSource`, `ConflictingDuplicate` (both `LoaderError`).
- `Corpus.records` (list, sorted by id), `Corpus.iter_records(kind=None)`, `Corpus.census() -> dict`.
- Every Round 6 script reads recorded LLM data only through these calls.

## CLI (`python -I scripts/r6/corpus/loader.py ...`)

| Command | Behaviour | Exit |
|---|---|---|
| `records [--kind K]` | one JSON record per line on stdout | 0; 2 refused |
| `census --out PATH` | write the census | 0; 2 refused |
| `census --check PATH` | regenerate and compare (CRLF-normalised); prints differing top-level fields | 0 equal; 1 differs; 2 refused |
| `attributes --write` | write both sidecars by rule `r6-attr-1` and update the pins in sources.json | 0 |
| `attributes --check` | regenerate both sidecars and compare bytes and pins | 0; 1 differs |

Options common to all: `--root DIR` (repository root, default from the script location), `--sources FILE`.
Refusals print `corpus: refused: <reason>` on stderr. Nothing is written to stdout except records or a summary line.
