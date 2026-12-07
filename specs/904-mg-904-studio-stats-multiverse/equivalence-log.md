# Equivalence log: `studio stats multiverse` (MG-904, FR-013)

Each stats.py function ported in MG-904 (C++ in src/analysis/experiment_stats_multiverse.cpp, Qt-free mg_core), the
command that exposes it and the tests that prove equality. stats.py is unchanged (`git diff main --
scripts/experiments/stats.py` is empty) and stays the parity oracle. Inputs: the planted cases of
tests/r6/stats/multiverse_reference.json, the make_pins.py synthetic edge tables and the hand-built tables
tests/r6/stats/r7/data/multiverse-* (dev, synthetic and planted inputs only).

| stats.py function | C++ (mg::xstats::) | command | proving tests |
|---|---|---|---|
| `validate_multiverse` (stats.py:1254) | validateMultiverse | `studio stats multiverse` (refusals, exit 2 `studio.usage.data`) | core.r7_stats_multiverse (pins: problems), governance.r6_stats_parity (invalid names), cli.r7_stats_multiverse (refusal texts) |
| `specification_curve` (1465) with `failure_value`, sampling, `first_seed` ordering | specificationCurve | `studio stats multiverse` (`curve`) | core.r7_stats_multiverse (curve sha256 pins, planted labels, baseline identity), governance.r6_stats_parity (every planted case and edge table, field by field), cli.r7_stats_multiverse (captures) |
| `curve_svg` (1514) | curveSvg | `studio stats multiverse` (`svg`, `svg_sha256`) | same; the SVG is compared byte for byte |
| `json.dumps` (compact, indented, sort_keys, ensure_ascii) | pyJsonDumps | `declaration_sha256` in the curve | core.r7_stats_multiverse, governance.r6_stats_parity |
| `multiverse_main` checks (raw sha256 against declaration and manifest, frozen-estimate precedence) and E39's pinned behaviour | studio_stats_multiverse.cpp | `--declaration`, `--raw`, `--manifest`, `--result`, `frozen_estimate` | cli.r7_stats_multiverse (one case per refusal, raw bytes kept LF by .gitattributes `-text`) |

Proposed experiments-path-map row for research (condition (a)): `stats.py multiverse` -> `studio stats multiverse
--declaration FILE --raw FILE [--manifest FILE] [--result FILE]`.

Results: see the group's final report (slot-5, feat/mg-903-905-stats-parity-2) and the gate ctest logs.
