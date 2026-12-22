# MG-2218 results (2026-12-21, slot 8, Release, Ninja)

## Tests run (all pass)

- `backlog.cap_0577.ac01_piano_roll_earcons` (Qt-free): place classes with every lock kind, precedence locked > note > rest,
  stepping with and without snap, both ends, three different cues of at most 0.25 s, unreadable lock list.
- `test_roll_sound_cues` (offscreen, no device): a walk plays three different cues, silence while the song plays, switched
  off plays none but still says the place, the choice survives a new window, song and history unchanged.
- Area suites, 206 tests: `test_layered_roll_*`, `test_roll_*`, `gui.roll_additions`, `gui.keymap_lists_roll_keys`,
  `test_shortcut_help`, `test_keyboard_action_map`, `test_keyboard_journey`, `test_access_task_paths`, `test_shell_*`,
  `ux.capability_map*`, `governance.ia_catalogue*`, `docs.ia_catalogue_view`, `docs.panel_reference*`,
  `governance/docs.r6_studio_action_audit`, `governance.interface_index` (0 defects, no change), `governance.r6_test_honesty`.

## Planted faults (each removed afterwards; the clean rerun passes)

| Plant | Caught by | Failing line |
|-------|-----------|--------------|
| one cue for every place (`tonesOf` always Note) | backlog.cap_0577.ac01_piano_roll_earcons | `CHECK failed: tones(note) == 1 && tones(rest) == 1 && tones(locked) == 2` |
| same | test_roll_sound_cues | `walkPlaysThreeCues() 'note != rest && rest != locked && note != locked' returned FALSE` |
| no cue at all (`play` returns at once) | test_roll_sound_cues | `silentWhileTheSongPlays() Compared values are not the same` |

## Generated files changed

ia-catalogue view, studio-action-audit json/md (one new action row each); `test_shortcut_help` roll row count 28 -> 29 (N and
Shift+N). No golden of a song changed.
