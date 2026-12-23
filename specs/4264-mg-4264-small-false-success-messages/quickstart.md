# Quickstart: MG-4264

Offline, with a build of this branch. The messages: [contracts/messages.md](contracts/messages.md).

```text
ctest -N -R "^cli\.small_messages$"      1 test
ctest -R "^cli\.small_messages$"
```

By hand, for the fill: compile a plan with drums and a bass and two sections to a project, then

```text
midigenesis mgl fill song.mgl song.mgproj --track DRUMS --before B --seed 3 --out-plan new.mgl --out-project new.mgproj
```

Expected: exit 0, and `note` says that the fill is only in `new.mgproj`.

Tests around it that must stay green: `core.song_from_source`, `cli.song_from_source`, `cli.chart_import`, `mgl.chart_import`, `core.song_open`,
`core.musicxml_import`, `cli.score_check`, `cli.studio_song.*`, `core.studio_song*`, `mgl.fill*`, `ws.*import*`, the command catalog tests.
