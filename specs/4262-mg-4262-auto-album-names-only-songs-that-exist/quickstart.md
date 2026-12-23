# Quickstart: MG-4262

Offline, with a build of this branch. Fields and messages: [contracts/album-truth.md](contracts/album-truth.md).

```text
ctest -N -R "^(cli\.album_names_real_songs|core\.r6_album_missing_track|test_album_loop_panel|backlog\.cap_0218\.ac03_album_loop_panel_live)$"      4 tests
ctest -R "^(cli\.album_names_real_songs|core\.r6_album_missing_track|test_album_loop_panel|backlog\.cap_0218\.ac03_album_loop_panel_live)$"
```

The last test runs the cases of the panel again and compares each run with `studio auto album-status`.

By hand: write an album brief with two song texts, spoil a chord in the second one (`HARMONY main { C | Xx }`), and run

```text
midigenesis_ws studio auto album --project DIR --album-brief brief.json --provider offline --seed 1 --json
```

Expected: exit 5, the message names the second track, and `midigenesis_ws studio album show --project DIR` still finds no album. Then give the bass
of a good text the range `C#2..C#2` and run the same command: exit 0, and a warning says that the bass is silent.

Tests around it that must stay green: `cli.r6_auto_album`, `cli.auto_album_*`, `core.r6_auto_album_*`, `core.r6_auto_loop*`, `cli.r6_auto_*`,
`album_record`, the command catalog tests.
