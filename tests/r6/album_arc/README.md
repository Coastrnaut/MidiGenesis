# MG-702 album arc tests

What this is: the album arc tests and their fixture albums.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed below.

- `r6_studio_album_arc.cmake` - CTest `cli.r6_studio_album_arc`: `midigenesis_ws studio album arc` on the fixture
  albums below (score, percentile, orders compared, golden `result.arc`, reruns byte-identical, no profile chosen,
  refusals). Registered only when `midigenesis_ws` is built.
- `album_arc_recorded_rerun.cmake` - CTest `cli.album_arc_recorded_rerun` (MG-2673): `--suggest-order` (advisory
  best order, never applied) and a recorded execution compared with a clean rerun in a fresh project.
- `album_timbre.cmake` - CTest `cli.album_timbre` (MG-2667): `studio album timbre` statuses, refusals, rerun identity.
- `order_profiles_frozen.cmake` - CTest `governance.r6_order_profiles_frozen`: the frozen catalogue
  `docs/lab/engineering/rounds/round6/contracts/order-profiles.md` (sha256 in `order-profiles.frozen.json`).
- `fixtures/*.json` - `mg.album/1` albums without song versions (planned energies only, margin 0.05), so the best and
  worst orders are known by construction: `rising6` (energies 0.1..0.6 rising: rise-v1 score 0, the best),
  `falling6` (the same tracks falling: score 5, the worst), `nine` (9 tracks: sampled), `stored-profile` (stores
  `order_profile: arch-v1`), `empty` (no tracks).
- `golden/rising6-rise-v1.json` - `result.arc` of rising6 under rise-v1.
