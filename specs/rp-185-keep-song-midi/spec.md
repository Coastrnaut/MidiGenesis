# Feature Specification: Research scripts keep every song as MIDI (RP-185)

**Feature Directory**: `specs/rp-185-keep-song-midi`
**Created**: 2026-12-05
**Status**: Draft
**Input**: Owner rule 2026-12-05, relayed by the research lead: every song a research script produces is kept as a
.mid file a person can import into a DAW, in the same layout as engineering's experiment runner; never overwritten,
never deleted. Engineering found research scripts under `docs/lab/` that delete their MIDI or overwrite it on rerun.

## Context

Engineering's preregistered runner (`scripts/experiments/run_experiment.py`, main) keeps every song a run makes under
`out/experiments/<id>/<run-utc>/songs/<arm>/<unit>_s<seed>.mid`, with the .mgl/.mgproj sources beside it under the
same name and one `songs/index.csv` per run (columns `file, kind, experiment, arm, unit, seed, model, sha256,
command`). Research scripts under `docs/lab/` call the offline CLI directly and either throw the MIDI away (temporary
folders removed, project files deleted, a work folder wiped at start) or write it to fixed paths that the next run
overwrites. This feature brings the research scripts to the same rule. It is research-owned work: only files under
`docs/lab/` (outside `docs/lab/engineering/`) and this spec directory change.

Scripts in scope (engineering finding plus the research survey of all 73 tracked Python files under `docs/lab/`):

| Script | Problem |
|---|---|
| `docs/lab/cookbook/sweep.py` | deletes every song after scoring (temporary folder) |
| `docs/lab/cookbook/listening_pairs.py` | deletes the project file; MIDI overwritten on rerun |
| `docs/lab/eng-support/tools/rp169_probe.py` | wipes its work folder at start |
| `docs/lab/paper/exp/x3_run.py`, `x12_run.py`, `x567_run.py`, `posthoc_x3_levels.py` | overwrite on rerun |
| `docs/lab/paper/exp/x8_run.py` | overwrites songs and deletes its earlier jsonl logs at start |
| `docs/lab/params/sweep.py` | overwrite on rerun |
| `docs/lab/songs/build.py`, `docs/lab/songs2/build.py` | overwrite on rerun |
| `docs/lab/ep-pilot/build.py` | overwrite on rerun; also overwrites the committed seed-1 MIDI in `docs/lab/ep-pilot/midi/` |
| `docs/lab/mg621-sentence/sentence_lab.py`, `reference_recurrence.py` | overwrite on rerun |
| `docs/lab/p1/extract.py` (survey) | overwrites the exported song when rerun with the same name |

Surveyed and out of scope: `docs/lab/paper/exp/x4_run.py` (already refuses to run over earlier output; it edits
workspaces imported from x12 songs and writes JSON state exports, no new song), `posthoc_x5_losses.py` (writes
decompiler messages and decompiled text of songs x567 already keeps, no new song), and every other script (no song
output: report, audit, git and governance tools). No research script calls `run_experiment.py` or `real_validation`,
so none needs engineering's `--experiment` option.

## Clarifications

### Session 2026-12-05

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: May a script still remove its own temporary working copy of a song after the song is kept? → A: Yes. A
  working copy made in the same run may be removed only after it was kept (cookbook `sweep.py` temporary folder,
  `listening_pairs.py` project file); the kept copy is the durable one.
- Q: What happens to a work folder a script used to wipe at start (`rp169_probe.py`)? → A: It is renamed to
  `<folder>.<utc>` (never overwriting) instead of deleted, so songs from runs made before this feature survive.
- Q: Are duplicate songs made for determinism checks (x12 `_rerun`, mgl `_a`/`_b`, x8 `_a`/`_b`/`_rt`) kept too? →
  A: Yes, every generated song is kept; the unit name carries the suffix so they do not collide.
- Q: Are rendered audio files (.wav) kept? → A: No. The rule covers songs as MIDI; audio renders stay where the
  scripts write them.
- Q: Is any songs index or kept file committed? → A: No. Kept songs and indexes stay in the gitignored `out/`; a
  later report may cite a path and the index sha256 only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Listen to any song a research run made (Priority: P1)

The owner or research lead opens a research run's songs folder, finds every song the run generated filed by arm,
unit and seed, and drags the .mid files into a DAW.

**Why this priority**: the owner rule; songs thrown away cannot be listened to or checked later.

**Independent Test**: run one in-scope script offline (or its song-keeping step on a throwaway file set in
`out/rp185/`), then check that the run's songs folder holds one .mid per successful generation and that the index
lists each with its hash.

**Acceptance Scenarios**:

1. **Given** a script that used to delete its MIDI after scoring, **When** it runs, **Then** every successfully
   generated song is in `out/experiments/<id>/<run-utc>/songs/<arm>/<unit>_s<seed>.mid` before the script removes
   its temporary copy.
2. **Given** a generation that produced a .mid and a .mgl/.mgproj, **When** the song is kept, **Then** the sources
   sit beside the .mid under the same name and `songs/index.csv` lists the .mid as `midi` and each source as `source`
   with its sha256.
3. **Given** a generation that failed (no output file), **When** the script continues, **Then** nothing is kept for
   it and the script behaves as before.

### User Story 2 - A rerun never destroys an earlier run (Priority: P1)

The research lead reruns a script; the earlier run's songs and logs stay where they were.

**Why this priority**: the owner rule "never overwrite or delete"; reruns are routine.

**Independent Test**: create two keepers for the same experiment id in the same second and keep the same file name
twice; check two distinct run folders and `_2` naming, and that no earlier file changed (hashes equal).

**Acceptance Scenarios**:

1. **Given** an earlier run folder for experiment `X`, **When** `X` runs again, **Then** a new `<run-utc>` folder
   is created (with a `-2`, `-3` suffix if the same second is taken) and the earlier folder is untouched.
2. **Given** a song name already taken inside one run, **When** another song with that name is kept, **Then** it is
   stored as `<unit>_s<seed>_2.mid` and both are listed.
3. **Given** `x8_run.py` finds jsonl logs of an earlier run in its output folder, **When** it starts, **Then** it
   renames them to `<name>.<utc>.jsonl` instead of deleting them.

### User Story 3 - Existing results and reports stay valid (Priority: P2)

Readers of the paper and lab reports keep the same numbers and paths.

**Why this priority**: committed evidence must not drift; the paper is pinned.

**Independent Test**: `git diff` of the feature touches no committed report, result, manifest, MIDI or ledger file;
each changed script still writes its working outputs to the same paths as before.

**Acceptance Scenarios**:

1. **Given** a changed script, **When** it runs, **Then** its working files (result JSON, jsonl rows, analysis
   inputs read by later scripts) are written to the same paths with the same content as before the change.
2. **Given** `ep-pilot/build.py`, **When** it runs, **Then** it no longer writes into the committed
   `docs/lab/ep-pilot/midi/` folder; the seed-1 songs it used to copy there are in its kept songs folder.

### Edge Cases

- Scripts run songs in parallel threads: keeping must be safe when several threads keep songs at once (one index,
  no lost rows, no name clash).
- Blind listening (`listening_pairs.py`): the index `command` column names the engine, i.e. the answer key; the kept
  songs folder is never the listening folder, so the key stays outside it.
- A temporary working copy made in the same run may be removed only after it was kept.
- Determinism duplicates (`_rerun`, `_a`/`_b`, `_rt`) are kept as separate units; .wav renders are not kept.
- A song produced only as a project file (a Python rewrite of a project: `x567_run.py` X6 perturbations,
  `sentence_lab.py` variants) has no .mid: the project is kept as the song with kind `source`; no extra CLI command is
  added to make MIDI (that would change the run's command logs).
- A script whose output folder is given by the user keeps that behaviour; the kept songs always go to `out/experiments`
  under the repository root, whatever folder the user gives.
- Unit or arm names with characters unsafe in file names are reduced to `[A-Za-z0-9._-]`, the same rule as engineering.
- A project directory source (folder) is copied whole and hashed over its files, the same rule as engineering.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every in-scope script MUST keep each song it generates (each successful output .mid; or the project
  file when the script makes no .mid for that song) in `out/experiments/<experiment>/<run-utc>/songs/<arm>/<unit>_s<seed>.<ext>`
  under the repository root, with `<run-utc>` in the form `YYYYMMDDTHHMMSSZ` like engineering's runner.
- **FR-002**: The .mgl and .mgproj sources of a kept song that exist at keep time MUST be kept beside it under the
  same stem (`<unit>_s<seed>.mgl`, `.mgproj`).
- **FR-003**: Each run MUST write `songs/index.csv` with the header `file,kind,experiment,arm,unit,seed,model,sha256,command`
  (engineering's columns and order) and one row per kept file; `file` relative to the songs folder, `kind` `midi` or
  `source`, `sha256` of the kept bytes; `model` empty for offline runs.
- **FR-004**: No script may overwrite or delete a kept file or an earlier run folder: a new run claims a new folder
  (suffix `-2`, `-3` if taken), a taken file name gets `_2`, `_3`.
- **FR-005**: `x8_run.py` MUST NOT delete earlier jsonl logs; it renames each to `<name>.<utc>.jsonl` (never
  overwriting) before writing new ones. `rp169_probe.py` MUST rename an earlier work folder to `<folder>.<utc>`
  instead of deleting it.
- **FR-006**: `ep-pilot/build.py` MUST NOT write into the committed `docs/lab/ep-pilot/midi/` folder; the committed
  files stay unchanged.
- **FR-007**: Every in-scope script MUST keep writing its existing working outputs to the same paths with the same
  content (results, rows and analysis inputs that later scripts read).
- **FR-008**: Each in-scope script MUST use one experiment id of its own (folder name), distinct across scripts, and
  arm/unit/seed values that identify the song within the run (listed in the plan's contract).
- **FR-009**: The keeping logic MUST live in one small shared research module under `docs/lab/` used by every
  in-scope script (no per-script copies), runnable with `python -I` and the standard library only.
- **FR-010**: Keeping MUST be safe under the scripts' thread pools (at most 4 helper processes, unchanged).
- **FR-011**: No committed report, result, manifest, MIDI file, paper ledger or engineering-owned file may change;
  no MIDI bytes are committed (only paths and hashes, if any).
- **FR-012**: Verification MUST be offline and free: no provider, network or paid run; the scripts' behaviour is
  checked by reading plus throwaway tests in the gitignored `out/rp185/`, and by an offline run of a script only where
  it needs no LLM or provider.

### Key Entities

- **Run songs folder**: `out/experiments/<experiment>/<run-utc>/songs/`, one per script run; holds arm folders and
  the index.
- **Kept song**: a .mid (or project file when no .mid exists) plus its sources, named `<unit>_s<seed>`.
- **Song index**: `songs/index.csv`, one row per kept file with kind and sha256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 15 of 15 in-scope scripts keep their songs; 0 in-scope scripts delete or overwrite a kept song.
- **SC-002**: In the throwaway test, a run that makes N songs leaves N `midi` rows in its index, each sha256 equal to
  the source song's bytes, and a second run leaves the first run's files byte-identical.
- **SC-003**: The feature's diff touches 0 committed reports, results, manifests, MIDI files or ledger files, and 0
  files outside `docs/lab/` (except `docs/lab/engineering/`, also untouched) and this spec directory.
- **SC-004**: x8 earlier logs: after a second start in the same output folder, 0 earlier log lines are lost.

## Assumptions

- Research lead decisions (reversible, autonomous run): experiment ids are short script names (plan contract);
  project-only songs are kept as projects; x4 and posthoc_x5 are out of scope for the reasons above.
- The committed `docs/lab/paper/artifact-manifest.json` and `x8-results.json` record script hashes at the time of the
  pinned run; they stay as historical records (the pinned script bytes remain in git history at the pin).
- The release binary under `build/windows-msvc/Release/` may be used for an offline check; no rebuild is done.
