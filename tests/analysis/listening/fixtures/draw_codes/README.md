# draw_codes.py golden fixture (MG-1140, research-owned)

Research makes and commits every file in this folder except this README. Engineering never edits them. Inputs are
synthetic item lists with stated seeds only, never the real listening set. CTest `listen.draw_oracle` reads them and
checks that the C++ draw (`mg::analysis::listen::drawPacket`) reproduces draw_codes.py byte for byte. Until
`manifest.json` exists the test exits 77 (skipped, never a pass).

## Layout

```text
manifest.json
<set>/pairs.csv     input, exactly as given to draw_codes.py --pairs
<set>/pool.csv      input, exactly as given to draw_codes.py --pool
<set>/key.json      draw_codes.py --key output, unchanged (schema lp1-draw-key.v1); absent for a refusal set
```

## manifest.json

```json
{
  "schema": "mg.listen.draw_fixture/1",
  "draw_codes_py_sha256": "<sha256 of draw_codes.py as run>",
  "research_commit": "<research/paper commit holding that draw_codes.py>",
  "sets": [
    {"name": "A", "dir": "A", "lanes": ["M", "T1", "T1b", "T2", "RR", "O-prod"],
     "draw_seed": 20261210, "order_seed": 20261211, "key_sha256": "<sha256 of A/key.json>", "exit_code": 0},
    {"name": "R1", "dir": "R1", "lanes": ["M"], "draw_seed": 1, "order_seed": 2, "exit_code": 5}
  ]
}
```

- `lanes`, `draw_seed`, `order_seed`: the `--lanes`, `--draw-seed`, `--order-seed` given to draw_codes.py.
- `exit_code`: draw_codes.py's exit code (0 ok; 5 validation, checked as `listen.validation`; 7 forbidden path, checked
  as `listen.forbidden_path`). `key_sha256` only for exit 0.

## What the test compares (exit 0 sets)

`key_sha256` against the file; the key's `pairs_csv_sha256`, `pool_csv_sha256`, `draw_seed`, `order_seed` against the
inputs; then `selection_sha256`, `mapping_sha256`, `part_a_n`, `part_a_o_on_side_a`, `part_b_n`, `part_b_pool_size`,
`part_b_non_mid_rows_skipped`, the counts of `part_b_duplicates_dropped` and `part_a_briefs_dropped`,
`part_b_lanes_present`, and every `part_a` entry (trial, code, pair_id, brief_id, seed_label, o_side, file_a, file_b,
side_a/side_b arm, file, sha256) and `part_b` entry (item, code, lane, file, sha256, filename) in order.

Suggested sets (tasks.md T003/T004): A 20 briefs (14 two-seed, 4 one-seed, 2 none); B 25 briefs; C six lanes with a
one-song lane, a sha256 repeated across lanes and non-`.mid` rows; D a pool of 7 songs; E an order seed whose code
draw hits a collision (whole-code redraw). The product refuses a brief with more than two complete rows, which
draw_codes.py accepts (it takes the first), so no exit-0 set should contain one.
