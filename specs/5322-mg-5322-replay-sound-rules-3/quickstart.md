# Quickstart: MG-5322

After a Release build, from the repository root:

```text
ctest --preset agent-ninja-release -R "mg_5322|mg_2609|r8_372|mg_3487|mg_3833|direction_effects|arp_minor_third|theme_repeat"
```

Expected: all pass. `backlog.mg_5322.ac01_sound_rules_replayed` and `backlog.mg_5322.ac01_check_archive` fail on the code
before the repair: the unchanged version made with rules 3 is called `differs`.

By hand: `midigenesis mgl compile PLAN --sound-rules 3 --project SONG.mgproj` makes such a song. Bring it into a studio song and
run `midigenesis studio song replay` on that song. The outcome is `reproduced`.
