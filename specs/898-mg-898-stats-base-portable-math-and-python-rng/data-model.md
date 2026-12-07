# Data model: MG-898

## Pin files (tests/r6/stats/r7/pins/)

- `math.json`: `{schema: "mg.stats.r7.pins.math/1", generator: "make_pins.py", count: 2000, functions: {exp|erfc|lgamma:
  {domain rule, args_seed, results: [hex bits]}}}`. Arguments are generated from RandomStream(seed).uniform() by an
  arithmetic rule written in the file, identical in C++ and Python.
- `sum.json`: `{cases: [{name, items: [numbers as written in JSON, ints kept as ints], python_sum: hex bits or int,
  plain_sum: hex bits}]}`.
- `repr.json`: `{cases: [[hex bits, repr, format_g]]}`.
- `rng.json`: `{seeds: [0, 1, 20261203], draws: 10000, sequences: {seed: {random|getrandbits32|randbelow1000|gauss:
  {sha256 of "\n"-joined repr lines, first: [first 5 repr strings]}}}, sample: [{seed, n, k, result}]}`.
- `draw_order.json`: `{percentile: {fixture, seed, indices[1000]}, cluster: {fixture, seed, draws[1000] as [level,
  index]}, permutation: {diffs, seed, flips[1000]}}`.

## Registered constants (studio stats describe result)

`{schema: "mg.stats.describe/1", source: "scripts/experiments/stats.py", constants: {NAME: value}, validated_methods:
{id: stats.py function}, tolerance: {closed, resampled}, generators: {...}}`. Every name is the stats.py name.
