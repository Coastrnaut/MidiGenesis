# RP-185 status

## Implementation (2026-12-05)

- Helper: `docs/lab/keep_songs.py` (`Songs`, `Songs.keep`, `command_of`, `set_aside`): engineering's layout
  `out/experiments/<experiment>/<run-utc>/songs/<arm>/<unit>_s<seed>.mid`, sources beside it, `songs/index.csv` with
  engineering's header; new run folder per run (`-2` if taken), `_2` for a taken name, thread-safe, never overwrites or
  deletes.
- Scripts changed (15): cookbook/sweep.py, cookbook/listening_pairs.py, eng-support/tools/rp169_probe.py,
  paper/exp/x3_run.py, posthoc_x3_levels.py, x8_run.py, x12_run.py, x567_run.py, params/sweep.py, songs/build.py,
  songs2/build.py, ep-pilot/build.py, mg621-sentence/sentence_lab.py, mg621-sentence/reference_recurrence.py and the
  survey finding p1/extract.py. Experiment ids and naming: [contracts/keep-songs.md](contracts/keep-songs.md).
- Destructive steps removed: x8_run.py renames earlier jsonl logs (`<name>.<utc>.jsonl`) instead of deleting them;
  rp169_probe.py renames the earlier work folder (`work.<utc>`) instead of `rmtree`; ep-pilot/build.py no longer
  writes into the committed `docs/lab/ep-pilot/midi/` (files there unchanged). Songs are kept only after a successful
  generation, so a stale file from an earlier run is never kept as new.
- Surveyed, out of scope (reasons in spec Context): paper/exp/x4_run.py, paper/exp/posthoc_x5_losses.py and the 56
  other tracked Python files under docs/lab (no song output). No research script calls `run_experiment.py` or
  `real_validation`, so engineering's `--experiment` option is not needed.

## Verification (offline, 0 USD)

- `out/rp185/test_keep.py` (throwaway, gitignored): layout, header, sha256, `_2` names, two runs in one second (`-2`),
  100 songs kept from 4 threads (100 rows, 100 files, no clash), missing song gives no row, project-only song, `set_aside` on
  files (twice in one second) and a folder: `ok`.
- `python -I -m py_compile` of the 16 changed Python files: ok; every diff read against FR-007 (working output paths
  and contents unchanged; keeps are added copies).
- Offline run, Release CLI of the main checkout: `reference_recurrence.py` twice (out/rp185/refrec-1, -2): two run
  folders `mg621-reference-recurrence/20261205T201120Z` and `20261205T201132Z`, each 72 rows (24 midi = 8 `_H` plans
  x 3 seeds, 48 sources), 0 sha256 or byte mismatches with the working .mid files, first run's 72 files unchanged after
  the second run, `reference_recurrence.json` identical between the runs, `git status` clean.
- `ctest --preset windows-msvc-release -R "^(governance|docs)\."` not run: this worktree has no configured build tree
  (research does not build), and the main checkout's Release tree predates the current check set (its
  `mg_repo_check` lacks `no-python-tooling`). The change touches only Python under `docs/lab/` (allowed by the
  `docs/lab/` entry of `no_python_tooling.cpp`) and `specs/rp-185-keep-song-midi/` (allowed by `specs/rp-`); the lead's
  post-merge governance/docs run is the backstop.

## Decisions (reversible, research lead)

- Copy, not redirect: working outputs stay where later scripts read them; results reproduce byte for byte.
- Project-only songs (x567 X6 perturbations, sentence_lab variants) are kept as `.mgproj` (kind `source`); no extra
  CLI command is added to render MIDI, so command logs stay as they were.
- `docs/lab/paper/artifact-manifest.json` and `docs/lab/paper/exp/x8-results.json` keep the script hashes of the
  pinned run as historical records.
- The listening-pairs index names the engines (answer key); it lives outside the listening folder.

## Spec Kit

specify, clarify (5 decisions), plan, checklist (requirements 16/16, review 26/26 after two spec fixes), tasks (22),
analyze (0 critical, 0 high; 1 medium fixed: offline check moved to reference_recurrence.py), implement (22/22),
converge (1 partial finding: listening-pair songs kept before rendering, appended as T023 and implemented; second
converge pass clean). Tasks 23/23.
