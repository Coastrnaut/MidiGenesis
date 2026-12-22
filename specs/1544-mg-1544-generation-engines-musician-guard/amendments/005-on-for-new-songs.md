# Amendment 005: the guard is on for new songs (AC-2)

**Date**: 2026-12-21 | **Branch**: `feat/g-guard-default` | **Changes**: the first decision of amendment 004 ("Off by default stays")

The owner decided on 2026-12-21, in the lead session: "yes, turn the guard on for new songs only".

## Decisions

- **On for a new song.** Every route that makes a new song runs the pad and bass guard and stores the setting with the song
  (`pad_bass_guard` = `on`).
- **A new song** is a song that a command or an action makes, or a song workspace whose song has no note yet. A song that has notes is not
  new: its stored setting holds, and without one the guard stays off.
- **Saved work keeps its notes.** Saved songs, plans stored with a song, replays and recorded runs without the setting are replayed with
  the guard off and give the same bytes as before.
- **Explicit off is respected**, on every route, and wins over the default.
- **Requests to a model do not change.** The setting is not part of a request, and it does not count in the revision id of a song, which
  requests carry. A song in which the guard repaired a line is another song and has another id.
- **Library defaults stay off.** Only the entry of a route turns the guard on, so experiment arms, the factory, the evaluation commands and
  the lab build the same songs as before.
- A plan that asks for a pedal, an engine that holds its note by design, and a part named as an intended one-note part stay exempt.

## Requirements

- **R-006**: Each route of the table MUST make a new song with the guard on and store the setting, without being asked.
- **R-007**: Each route MUST accept an explicit off. The song then has the bytes it had before this amendment and no stored setting.
- **R-008**: A song with notes and without the setting MUST replay, regenerate and recompile as before.
- **R-009**: The requests built for a model and the outputs that experiment arms or the factory compare by hash MUST NOT change.
- **R-010**: `studio reproduce` on a plan file with a recording MUST also find a recording made with the guard on, and name it.
- **R-011**: A session of the window that was interrupted MUST resume with the setting it started with.

| Route | New song when | Explicit off |
|---|---|---|
| Window: compose offline, with Claude, with a local model; brief; composer session; MGL plan into an empty song; album run | always, or the open song has no note | Generate menu, "Pad and bass guard" unticked (kept) |
| `midigenesis generate` | always | `--no-guard-pad-bass` |
| `midigenesis batch` | always | item key `"guardPadBass": false` |
| `midigenesis mgl compile` | without `--base` | `--no-guard-pad-bass` |
| `midigenesis recipes compose` | always | `--no-guard-pad-bass` |
| `midigenesis song-from-source` | always | plan key `"guard_pad_bass": false` or `--no-guard-pad-bass` |
| `midigenesis pipeline` | without `--project` | document key `"guardPadBass": false` or `--no-guard-pad-bass` |
| `midigenesis_ws import` and `album add-track` of an MGL plan | always (the notes are made there) | `--no-guard-pad-bass` |
| `studio song create` | always | `--guard-pad-bass false` |
| `studio plan apply`, `studio plan diff` | the song has no note | `--guard-pad-bass false` |
| `studio auto run`, `studio auto album` | a new run | `--guard-pad-bass false` |
| MCP `mgl.compile_candidate` | without `project_id`, or the song has no note | `guard_pad_bass: false` |
| MCP `workspace.create_song` | always | `guard_pad_bass: false` |

## Kept off, by decision

- `studio COMMAND --input PLAN.mgl` measures a plan file; experiments read these numbers.
- `studio lab`, `studio bench`, the validity sets, the comparative benchmark, the revision, prompt kit and album arms, and the factory.
- `workspace.open_project` (MCP): it opens a plan that is already stored.

## Tests

`backlog.cap_0182.ac02_new_songs_guarded` (core routes: on for a new song, off for an old one, explicit off, unchanged revision id),
`cli.pad_bass_guard_routes` (each command: default, off, replay of an old song) and `backlog.cap_0182.ac02_window_guard` (the window).
Planted failure for each: the default is off again.

## Results (2026-12-21)

Old songs: workspace songs and a project made by the build before this amendment replay as `reproduced` with the same SMF
sha256 and store no guard; `mgl compile --base old.mgproj` gives the same MIDI bytes.

Goldens and pins that changed, each checked with `--no-guard-pad-bass`, which gives back the old bytes:

- `tests/cli/expected/presets_unchanged_mg3743/hashes.txt`: `polymetric_additive` 0f5dd6d908ef... to 4b14c77939af...; the guard
  repairs the held bass in sections a1, b and outro. The other 56 presets are unchanged.
- `tests/journeys/r6/goldens/cli.txt`: `a-plan-apply content_hash`, `a-song-mid result.score_hash` and `a-song-mgproj
  result.output.sha256`; the new song stores the guard setting, while its notes and MIDI bytes stay the same.
- MCP catalogue (`tests/fixtures/mcp/interop/tools.catalog.txt`, `mgl.compile_candidate` and `workspace.create_song`), the
  CLI reference, command catalogue, studio action audit and the generated `scripts/experiments/studio.py` client: the new
  `guard_pad_bass` argument and its default.

Kept as it was: `regression.x1_census` (a paper determinism pin) runs its `mgl compile` and `generate` commands with
`--no-guard-pad-bass`, as X1 ran before the guard existed, so `hashes_v2.tsv` is unchanged. Without the switch, B17 seeds 1
and 2 would change (bass repaired by the guard).
