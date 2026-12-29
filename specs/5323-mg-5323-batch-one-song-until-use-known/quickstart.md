# Quickstart: check that the first song goes alone

No live provider: the tests use the fake Claude Code program or a stand-in route. Build and test through the tokens (CLAUDE.md, slot rules):

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "factory"
```

| Look at | Expected |
|---|---|
| `core.factory_first_song_alone` | OK: one send while the first song is held; failed, uncertain and zero-length songs keep the rule; no full reading: 0 sends |
| `cli.factory_first_song_alone` | OK: 89%, 4 points, no `--jobs`: one attempt folder, then a pause, exit 4 |
| `core.factory_held` | OK: a booked song that is refused while the use is unknown is sent once by the next start |
| `test_factory_first_song_alone` | OK, offscreen: the line is there while the first song is made, gone after it |
| `core.factory_usage_estimate`, `cli.factory_usage_headroom` | OK, with MG-4573's numbers unchanged |

By hand, without cost: `midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage` with an arm whose program is the fake Claude Code of `tests/`; the line of the
[contract](contracts/first-song-alone.md) appears once per waiting cell.
