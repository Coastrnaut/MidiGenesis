# Research: MG-913 corpus commands

## D1 Records as JSON objects
- Decision: a record is an mg::Json object with exactly corpus.py's keys (blank() plus updates).
- Rationale: corpus.py records are dicts printed with sort_keys; mg::Json objects are sorted maps, so `corpus read`
  and the taxonomy see the same shape; raw source rows are kept as Json for the duplicate comparison.
- Alternatives: a C++ struct (needs a second mapping to JSON and a separate raw store).

## D2 Python file formats and rounding
- Decision: `--out`, `--json-out` and sidecar regeneration use analysis::pyjson::dumps(v, 1) plus "\n"
  (json.dumps(sort_keys=True, indent=1, ensure_ascii=False)); ratios use pyjson::round(x, 6).
- Rationale: MG-927 proved the helper byte-identical to CPython for these forms.

## D3 Regular expressions
- Decision: std::regex (ECMAScript) for KEY_RE, METRE_RE, LINT_RE, COMPILER_RE, P1_CODE_RE and the holdout line
  patterns; ASCII-only inputs make `\b` and `\d` agree with Python's re for every planted and recorded string.
  The P1 table's "×" is matched as its UTF-8 bytes.
- Alternatives: hand parsers (more code, same result).

## D4 Duplicate comparison
- Decision: for an identity seen before, compare the keys present in both raw objects with Json equality; Python
  compares 1 and 1.0 as equal, so numbers compare by value (int vs double equal when numerically equal).
- Rationale: matches `first[k] != raw[k]` for the recorded types.

## D5 Holdout git queries
- Decision: an interface `GitQuery {addedCommits(path), statusPorcelain(path), isAncestor(a, b)}`; the studio
  supplies one over core::runCommand("git", {"-C", root, ...}) and runs it only after unseal.json exists.
- Rationale: keeps mg_core testable with a fake; the core test covers every verdict without git; the CLI test covers
  the real git path on a planted repository.

## D6 Single-reader check
- Decision: a CMake -P script that scans code files (*.py, *.cpp, *.h, *.cmake, CMakeLists.txt, *.ps1) under scripts/,
  src/, tools/, tests/ for `corpus_sources.json` and the recorded evidence folder names; allow-list: corpus.py,
  corpus_sources.json, src/analysis/corpus*.cpp, include/midigenesis/analysis/corpus.h, src/cli/studio_corpus.cpp,
  the check itself, and the existing Round 6 experiment tests that only skip when the recorded sources are absent, all listed inline in the check (no separate allow-list file); the recorded evidence folder rule applies to scripts/experiments as corpus.py EVIDENCE_RE; a planted second reader in WORK
  must fail it.
- Alternatives: a repo_check C++ check (heavier; the cmake governance pattern is current for R7 checks).

## D7 Holdout guard
- Decision: any `--root`, `--sources` or listed source path whose normalised text contains the segment pair
  `out/r6-holdout` or the backup folder name is refused (exit 7) before any filesystem call.
- Rationale: condition (b); the guard costs a string check.

## D8 Defaults
- Decision: defaults are relative to `--root` (default "."): sources scripts/experiments/corpus_sources.json,
  registry docs/mgl/grammar/diagnostics.json, P1 docs/lab/p1/RESULTS.md.
- Known difference: corpus.py taxonomy defaulted sources, registry and P1 to its own repository even with --root; the
  studio uses `--root` (pass the options explicitly to match).
