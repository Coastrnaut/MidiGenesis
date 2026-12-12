# NE5' contract fixtures (MG-1148)

What this is: hand-typed contract fixtures of the independent NE5 endpoint.
How to run it: nothing to run here; the test `ne5.independent_multiset` reads them (run with `ctest --preset
windows-msvc-release`).

Used by `ne5.independent_multiset` (`../Ne5Multiset.cmake`).

- `hex/*.hex`: hand-typed SMF listings, one event per line with its delta and absolute tick in a `#` comment.
- `mid/*.mid`: produced once from the listings with `mg_oracle_smf --hex2mid hex/<name>.hex mid/<name>.mid` and
  committed; `manifest.sha256` pins each file (`<sha256>  <path relative to tests/oracles>`), including the two
  reused corrupt files of `../../fileformat/planted/`. The test re-derives every `.mid` from its listing and requires
  the bytes, the committed file and the manifest to agree.
- `songs/*.json`: song inputs in the `ne5-song-v1` form (contracts/ne5-reports.md of the spec); `smf` is relative to
  the song file.
- `expected/<case>.multiset.tsv`: the multiset file after its header line (column line plus event lines), written by
  hand before the endpoint code existed. `expected/<case>.verdict.txt`: `exit=`, `verdict=` and one
  `failure=<code> <key field>` line per failure in report order.
- `cases.txt`: `case <name> <song json> <expected stem>` rows and `refuse <name> overwrite|path` rows.

To add a case: type the listing in `hex/`, derive the `.mid` with `--hex2mid`, add its sha256 line to
`manifest.sha256`, write the song input and the expected files by hand, then add a `case` row.
