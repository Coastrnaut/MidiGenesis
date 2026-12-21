# Amendment 004: the guard on every route (AC-2)

**Date**: 2026-12-21 | **Branch**: `feat/g-open-points` | **Scope**: the seven routes that the spec named as open: window compose, engine
tracks in MGL plans (with MCP `generator.apply`), the AI song path, song-from-source, pipeline, regenerate and recipes.

## Decisions

- **Off by default stays.** No stored song, package or golden changes. AC-2 says "never"; with the guard off an engine can still write a
  stuck line. Making it the default would change songs that people already have, so it stays a decision for the lead.
- **The setting is stored with the song**, as song metadata and only when it is on: `pad_bass_guard` = `on` and, when one-note parts are
  intended, `pad_bass_one_note_riff` = role names separated by commas. A song without the setting has neither key.
- **A later step follows the stored setting.** A value given with the step (on or off) wins; without one the setting of the song holds.
- **A repair never touches a locked note or a note outside the bars being made.** They count when a line is judged.
- **When a repair is not possible** (a register of one pitch, or locked notes that are the stuck line themselves) the repair says what is
  left. It never claims that the line is mended.

## Requirements

- **R-001**: Each route in the table MUST offer the switch, store the setting with the song and name every repair with section, track,
  engine, bars and reason.
- **R-002**: With the guard on, no pad or bass line that a route makes MUST have a finding of FR-001, except lines of engines that hold
  their note by design, parts named as intended one-note parts, and what the repair names as left.
- **R-003**: With the guard off every route MUST give the same bytes as before, and MUST NOT store the setting.
- **R-004**: Replaying a stored plan (`studio reproduce`) MUST use the stored setting, so that a guarded song replays as identical.
- **R-005**: Naming a one-note part without the guard MUST be refused.

| Route | Switch | Repairs named in |
|---|---|---|
| Window: compose offline, with Claude, with a local model; regenerate the selection | Generate menu, "Pad and bass guard" (kept in the settings) | a notice per repair and a count in the status line |
| MGL compile (command line) | `--guard-pad-bass`, `--one-note-riff` | the compile output |
| MGL in a song workspace (`studio plan apply`) | `--guard-pad-bass` | `pad_bass_repairs` of the answer |
| MCP `generator.apply` | `guard_pad_bass`, `one_note_riff` | `pad_bass_repairs` of the answer |
| AI song path (`studio song`) | `--guard-pad-bass` | `pad_bass_repairs` of the answer |
| `song-from-source` | plan keys `guard_pad_bass`, `one_note_riff`, or the switches | `pad_bass_repair:` lines |
| `pipeline` | document keys `guardPadBass`, `oneNoteRiff`, or the switches | the report |
| Recipes | `--guard-pad-bass`, `--one-note-riff` | the manifest |

## What stays open, by decision

- `studio auto` and the first song that a session imports have no switch of their own. They follow the setting stored with the song.
- MCP `mgl.compile_candidate` and briefs follow the stored setting too.

## Tests

`backlog.cap_0182.ac02_pad_bass_guard_on_every_route` (every core route with an engine that is really stuck: the finding is there with the
guard off, gone with it on, and each repair is named), `cli.pad_bass_guard_routes` (the switches of the commands),
`TestMcpGenerators::applyGuardsPadBass` and `backlog.cap_0182.ac02_window_guard` (the menu switch, the setting and the notices).
Planted failure: a route drops the setting; the stuck line comes out and the test fails. Run once for each of plan compile, plan patch
(which MCP `generator.apply` uses), regenerate, pipeline, new part versions, song from a source, recipe and new song: all eight failed as expected (2026-12-21). The window switch, the MCP argument and the
`mgl compile` switch were dropped in the same way and their three tests failed too.

Two limits of the tests. No engine that a recipe accepts was found stuck over a recipe's chords (every such engine was tried with each
parameter at its lowest and highest value), so for recipes the test sees the switch and the stored setting, not a repair. A genre whose
bass is a pedal engine (techno, industrial metal) keeps its held note with the guard on: that engine holds the note by design.
