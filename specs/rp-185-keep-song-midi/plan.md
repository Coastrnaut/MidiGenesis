# Implementation Plan: Research scripts keep every song as MIDI (RP-185)

**Branch**: `research/keep-midi` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-185-keep-song-midi/spec.md`

## Summary

Add one small standard-library module, `docs/lab/keep_songs.py`, that claims a fresh run folder
`out/experiments/<experiment>/<run-utc>/songs/` and copies each song (with its .mgl/.mgproj sources) into
`<arm>/<unit>_s<seed>.<ext>`, appending one row per kept file to `songs/index.csv` with engineering's columns. Each
of the 15 in-scope scripts creates one `Songs(<experiment>)` per run and calls `keep(...)` right after each successful
generation, before any removal of its own working copy. Working outputs stay where they were (results unchanged).
Two scripts also stop destroying earlier files: `x8_run.py` renames old logs aside, `rp169_probe.py` renames the old
work folder aside; `ep-pilot/build.py` stops copying into the committed `midi/` folder.

## Technical Context

**Language/Version**: Python 3.12 (`python -I`), standard library only (csv, hashlib, shutil, threading, pathlib)

**Primary Dependencies**: none new; the scripts already call the offline Release CLI (`midigenesis.exe`)

**Storage**: files under the gitignored `out/experiments/`

**Testing**: throwaway offline test in `out/rp185/` (not committed): keeper unit checks (layout, index, hashes,
no-overwrite, two runs in one second, threads, set_aside) plus one free offline script run (`mg621-sentence/reference_recurrence.py`
with an explicit exe, twice, into `out/rp185/`), `py_compile` of every changed script, and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`
if a configured Release tree is present (research/doc-only rule: no native build)

**Target Platform**: Windows x64 developer machine (research)

**Project Type**: research scripts (docs/lab, research-owned)

**Performance Goals**: copying adds one file copy and one hash per song; negligible against a CLI call

**Constraints**: offline, no provider, no paid runs; never overwrite or delete a kept file; no edits outside
`docs/lab/` (except `docs/lab/engineering/`, untouched) and this spec directory; committed outputs unchanged

**Scale/Scope**: 15 scripts, 1 new module (~110 lines)

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: no build change; research Python only, allowed under `docs/lab/` by `no_python_tooling` |
| II Offline deterministic core | Pass: no core change, no network |
| III Safe optional integrations | Pass: no provider path touched |
| IV Verified MIDI correctness | Pass: MIDI bytes copied verbatim, sha256 recorded |
| V Test-first evidence | Pass: throwaway tests before script edits are trusted; evidence named in quickstart |
| VI Honest quality, no unsupported claims | Pass: no listening claimed; songs only kept |
| VII Provenance/privacy/license | Pass: no MIDI bytes committed; listening keys stay outside listening folders |
| C++-first tooling rule | Pass: experiment/research Python under docs/lab, brief, one new module |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/rp-185-keep-song-midi/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/keep-songs.md      # module API, index format, per-script experiment ids and naming
└── checklists/
```

### Source Code (research-owned)

```text
docs/lab/keep_songs.py                 # new shared helper
docs/lab/cookbook/{sweep,listening_pairs}.py
docs/lab/eng-support/tools/rp169_probe.py
docs/lab/paper/exp/{x3_run,x8_run,x12_run,x567_run,posthoc_x3_levels}.py
docs/lab/params/sweep.py
docs/lab/songs/build.py  docs/lab/songs2/build.py  docs/lab/ep-pilot/build.py
docs/lab/mg621-sentence/{sentence_lab,reference_recurrence}.py
docs/lab/p1/extract.py
```

**Structure Decision**: one module at the `docs/lab/` root because the callers live in eight different folders;
each caller adds `docs/lab` to `sys.path` (they run with `python -I`, which does not add the script folder).

## Complexity Tracking

None.
