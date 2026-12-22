# Research: MG-2832

## R1 What "the first command's exact album" is
- Decision: the album token `result.album.revision` of the first `auto album` run (`a1-<sha256>`), passed as `--album`.
- Rationale: the token names the stored album revision; `--album` selects it in every album command.

## R2 Proof that it is persisted, not in memory
- Decision: every command is its own process, and one read happens on a copy of the project folder made after the run.
- Alternatives: comparing on-disk files directly (couples the test to the storage layout).

## R3 What is compared
- Decision: `result.album.token`, `result.report` (JSON text) of `album duplicates`, and `result.tracks[i].song_revision`
  against `album export`'s `result.album.track_sources[i].song_revision`, as MG-2825 already does for the default album.
