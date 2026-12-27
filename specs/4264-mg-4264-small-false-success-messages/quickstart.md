# Quickstart: MG-4264

Offline, with a build of this branch. The messages: [contracts/messages.md](contracts/messages.md).

```text
ctest -N -R "^(cli\.small_messages|backlog\.mg_4264\.left_out_tracks_are_named)$"      2 tests
ctest -R "^(cli\.small_messages|backlog\.mg_4264\.left_out_tracks_are_named)$"
```

By hand, for the fill: compile a plan with drums and a bass and two sections to a project, then

```text
midigenesis mgl fill song.mgl song.mgproj --track DRUMS --before B --seed 3 --out-plan new.mgl --out-project new.mgproj
```

Expected: exit 0, and `note` says that the fill is only in `new.mgproj`.

Tests around it that must stay green: `core.song_from_source`, `cli.song_from_source`, `cli.chart_import`, `core.chart_import`, `cli.score_check`, `cli.r6_studio_song`,
`cli.studio_song*`, `core.studio_song*`, `core.r6_studio_song*`, `cli.compose_unused_words`, `backlog.mg_3110.*`, the other cases of
`song_open_check` (`backlog.cap_0220.*`, `backlog.mg_3525.*`, `backlog.mg_1604.*`), `*musicxml*`, `cli.r6_studio_catalog*` and
`governance.r6_studio_catalog*`.
