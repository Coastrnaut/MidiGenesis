# Data model: RP-182

**PathMapping** (one row of `docs/lab/round6/experiments-path-map.md`)
- `old`: a `scripts/r6/...` path (file or folder, trailing slash for folders) as named in research-owned text.
- `new`: the replacement path, or one of `kept: frozen` (only inside frozen entries), `dropped` (covered by another
  path already in the same file list), `to C++` (repository check under the owner's C++-first rule).
- `reason`: one line.
- `named_in`: the research-owned files naming it before the change.

Rules: every distinct old path has exactly one row (SC-001); a `new` path under `scripts/experiments/` is one of the
five existing modules, one of the three new modules of research D1, an `eNN/analysis.py`, or a flat data file;
`tests/r6/` for planned tests.
