# MG-640 Song and album guide: evidence notes

Branch `feat/mg-640-song-album-guide` in slot-3, based on main d94fcab1. Release build of the slot (configured and
built in the slot; no Debug build, as the speed rules require). Documentation and checker only: no product code changed.

## What was built
- `docs/guides/song-and-album.md`: stages S0, S1, S1.5, S3-S8 (9 song steps) and 6 album steps, each naming a
  command or MCP tool; rules (offline default, consent, budget reservation, announced fallback, no provider switch,
  no automatic resend, approvals/locks/stale refusal); budget estimates labelled as estimates; "Not yet available"
  (MG-633, 636, 637, 638, 641, 642 and the album bible/track list/critic diff prompt requests that no command runs);
  reference table generated from the live catalogues.
- `scripts/song_album_guide_check.py` (+ `--self-test`, `--write`), registered as CTest
  `docs.song_album_guide_mg640` and `docs.song_album_guide_negative` (tests/round5_song_album_guide.cmake, one include
  line in tests/CMakeLists.txt). Link added to the quickstart's "Next steps".

## Results (raw logs in this folder)
- red-phase.log: guide absent -> exit 2; draft -> 5 defects (an unknown preset `pop_ballad`, MCP --help usage
  lines not yet parsed, generated block empty) -> exit 1.
- Green: `song album guide: 15 steps, 27 commands, 20 tools, 10 metrics, 1 presets checked; 0 defects`;
  self-test `all 11 defects detected` (one per defect class) (ctest-mg640.log).
- ctest-negative-proof.log: an injected quality claim makes the CTest fail (the guide was restored afterwards).
- ctest-governance-docs.log: `ctest -R "^(governance|docs)\."` with -j 8 at below-normal priority: 107/109 passed;
  governance.ledger_extend_negative and governance.ledger_extend_round5_negative timed out at 600 s under host load
  (every unittest case in them reported ok). Rerun alone: both passed (428 s and 443 s), ctest-governance-rerun.log.
- docs-check.log: docs_check.py reports 9 defects, all of them before this feature and outside its files (count markers in
  README.md, docs/guides/api-mcp-setup.md, docs/metrics/README.md and docs/mgl/README.md; 3 sample hashes). The
  new page adds 3 mg-verify blocks and links, all clean.

## Findings for the lead (not changed here: shared files)
- CTest `docs.check` passes although docs_check.py prints 9 defects: its PASS_REGULAR_EXPRESSION
  `"docs check: ... .*; 0 defects"` contains a semicolon, which CMake turns into a list of two regexes, the first of
  which matches any summary. Fixing it (e.g. `[^ ]* 0 defects`) will expose the 9 defects above. This feature's own regexes contain
  no semicolon.
- `midigenesis mgl` usage text omits `validate --lint` (MG-619); the checker accepts it only because an mg-verify
  block runs it (contract note).

## Limitations
- The checker checks names, options and policy wording; whether a reader can follow the chapter is human-only
  validation and is not claimed. No provider was contacted; no listening was done; budget figures are research
  estimates.
- Divergence: predecessor MG-639 (build cache) was in progress elsewhere; this guide does not depend on it.
