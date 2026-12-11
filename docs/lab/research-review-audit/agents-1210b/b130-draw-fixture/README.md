# b130: MG-1140 draw-oracle fixture data (for tests/analysis/listening/fixtures/draw_codes/)
Synthetic inputs only (no song, index or run output read). Engineering copies this folder unchanged; the format is the
header of `tests/analysis/listening/test_listening_draw.cpp` (61b81ad01). Oracle: `agents-1210b/b64/draw_codes.py`,
sha256 in `manifest.json`, run as `python -I -B draw_codes.py --pairs <dir>/pairs.csv --pool <dir>/pool.csv --key K
--packet-dir P --draw-seed 20261210 --order-seed S` (default lanes `M,T1,T1b,T2,RR,O-prod`; K and P in scratch, K outside P).
`key.json` is the `--key` output unchanged, present only for exit 0. `research_commit` is research/paper HEAD at the run.
Inputs follow b119 §10 (`pairs(B,two,one)`, `pool(sizes, extra)`, h(x) = sha256 of UTF-8 x, CSV UTF-8, LF, no BOM).
No exit-0 set has a brief with more than two complete rows.

| Set | Built as | exit | key.json sha256 |
|---|---|---|---|
| A | G1: pairs(20,14,4), pool(30,8,6,24,12,1), order 20261211 | 0 | e2c9fa3f…f55995a |
| B | G2: pairs(25,25,0), G1 pool, order 20261211 | 0 | 1ba95aa5…a85172 |
| C | G1 pairs + G1 pool + `RR,C:/synthetic/RR/dup.mid,h("M1")` (6 lanes, one-song lane O-prod, non-.mid rows, cross-lane duplicate kept in M), order 20261211 | 0 | 3d39d326…ba6c79 |
| D | G4: pairs(3,2,1), pool(4,0,2,0,0,0) + the same dup row, order 20261211 | 0 | ca71fee9…a9d93 |
| G3 | G1 inputs, order 20261212 (selection = A, mapping differs) | 0 | 225d613d…953d1 |
| G5 | pairs(4,0,0) (n = 0), G1 pool, order 20261211 | 0 | bd75f0af…a904a |
| X5 | D's pairs with row 1 `f_rc` set to 3 while `complete` = yes; pool(4,0,2,0,0,0) | 5 | - |
| X5L | D's pairs; D's pool plus one row in lane `Z` (not in --lanes) | 5 | - |
| X7 | D's pairs; D's pool plus one row whose lane value contains the word b64 `blocked()` refuses (no path) | 7 | - |
Every G1-G5 digest (pairs, pool, selection, mapping, key) equals b119 §10 / b125 in full. C has the same selection and
mapping as A (the duplicate is dropped before the draw) and `part_b_duplicates_dropped` = 1.
Set E (code collision): not supplied. E is covered by the planted repeating stream in the product test (engineering
dropped the seed search, research lead 2026-12-10).
sha256 of every file (README excluded):
```
e2c9fa3fc409489811c9dcb5687e3e354db6d4880d248f670f04e4929f55995a A/key.json   5c416479329d6165c8f00e89af1d8e91a03016b334c69e26fcac2071b3196b28 A/pairs.csv
c2c274c686a35c420656c6e4b01e82870060fa6f25534f7bcbde8d2d2c00dedc A/pool.csv   1ba95aa57e8323265e21ca763835fe3ebd2eacc81cd24f153b6d490652a85172 B/key.json
ede967a197b423c5f3aaeab2f2b84b49ee56e558c0df9047c46634a6bb1f3c47 B/pairs.csv   c2c274c686a35c420656c6e4b01e82870060fa6f25534f7bcbde8d2d2c00dedc B/pool.csv
3d39d326faeb008dc2a4a93c4e40635f34d7e944c34fb3b9594e3b6725ba6c79 C/key.json   5c416479329d6165c8f00e89af1d8e91a03016b334c69e26fcac2071b3196b28 C/pairs.csv
cab03fe3cfae5e0cdd2def62dfae9300e217b25e101ec5bacf6ad01b0a875960 C/pool.csv   ca71fee95eababaff02ae66b288c951cd62084b1c4f72c7b0ead16f1fe9a9d93 D/key.json
5f28d50bd653dfdbd36efdda8fdfb397e5174d22fb20bb6e2114e1907dfefbb2 D/pairs.csv   f80ddd2498e73f3ae963afee8cf4eb8cd2295027bb7a3921adbc25505cf6163c D/pool.csv
225d613d3ec9d5c66ddb1a3596f65a46cc4f9648fcdbac80e60c4725391953d1 G3/key.json   5c416479329d6165c8f00e89af1d8e91a03016b334c69e26fcac2071b3196b28 G3/pairs.csv
c2c274c686a35c420656c6e4b01e82870060fa6f25534f7bcbde8d2d2c00dedc G3/pool.csv   bd75f0af679a78d8eb6bcdb637b36ea5c26df3d101b44888cdc8c4b67a0a904a G5/key.json
0b6b4fb04c34552c49aed6085e655a773bac40cba0ccac0836d8509b9a663619 G5/pairs.csv   c2c274c686a35c420656c6e4b01e82870060fa6f25534f7bcbde8d2d2c00dedc G5/pool.csv
55ba0a00ed913a636c954912895d004002865bc2ec2cd1f245531127781b80ad X5/pairs.csv   b1d14b28dea339088ab8e2c9eacd15f8214e88739607a4267d7f848dcbd61586 X5/pool.csv
5f28d50bd653dfdbd36efdda8fdfb397e5174d22fb20bb6e2114e1907dfefbb2 X5L/pairs.csv   155cf06d663240bd0e3ca03f37f00f7334304def8a08c81e3ba55fa96162c8de X5L/pool.csv
5f28d50bd653dfdbd36efdda8fdfb397e5174d22fb20bb6e2114e1907dfefbb2 X7/pairs.csv   3a9546c08298f1eedfa7f6e2d3121b0c3346e1fe720a922584863b9392e47c17 X7/pool.csv
9034b56340847583c857ee82f69d47b0c62d405924bd950b458de606c1f749cc manifest.json   
```
