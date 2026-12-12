# Research: existing writers and checkers

Checked on `origin/main` db4cb7b6b with `git grep -n "index.csv" -- tools src scripts/experiments cmake`.

- **Decision**: a new short CMake script. **Rationale**: no existing command writes an index for songs already on disk.
  **Alternatives considered**:
  - `scripts/experiments/run_experiment.py` and `tools/evidence/run.cpp`, `run_steps.cpp`: add a row (file, kind,
    experiment, arm, ...) when a running experiment keeps a song; they cannot index an old folder.
  - `mg_evidence kit` (`tools/evidence/kit/run/run.cpp`): appends `path,bytes,sha256` rows for accepted attempts only.
  - `mg_evidence kit verify --index FILE --root DIR`: checks an index, but needs the column order `path,bytes,sha256` and
    reports every non-song file as unlisted. So the script has its own check mode.
  - `cmake/repro_manifest.cmake`: lists a whole release folder as `sha256 size path`, recursing without a holdout rule.
- **Decision**: walk one directory at a time. **Rationale**: a recursive listing would enter holdout folders.
- **Decision**: refuse an existing index with other content. **Rationale**: it may be a record (the partial E02 copy).
