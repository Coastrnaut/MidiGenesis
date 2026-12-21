# MG-3821 times (every run measured is listed; no run is left out and none is the best of several)

## Before, from gate logs (`.autonomy/evidence/<id>/<run>/test-*.log` of the main checkout), seconds

| gate run | census | _2 | _3 | _4 | catalog |
|---|---|---|---|---|---|
| MG-3771/20261220T102823Z | 117.9 | 116.3 | 113.5 | 110.2 | not run |
| MG-3771/20261220T110633Z | 119.9 | 118.1 | 114.4 | 111.5 | not run |
| MG-1834/20261220T122206Z | 110.9 | 110.3 | 106.6 | 102.9 | not run |
| MG-1834/20261220T144457Z | 75.4 | 74.5 | 70.4 | 67.9 | not run |
| MG-1009/20261220T161104Z | 77.5 | 82.6 | 79.6 | 77.0 | 108.2 |
| MG-1445/20261220T174152Z | 84.1 | 88.3 | 85.0 | 84.6 | 106.4 |
| MG-1445/20261220T204502Z | 73.5 | 76.2 | 74.0 | 70.6 | 105.1 |
| MG-1734/20261220T215414Z | 115.4 | 97.5 | 93.8 | 89.9 | 190.2 |
| MG-1734/20261220T232939Z | 204.8 | 200.0 | 193.6 | 185.2 | 297.4 |
| MG-1043/20261221T010142Z | 101.6 | 97.8 | 97.6 | 95.3 | 208.0 |
| MG-1734/20261221T025449Z | 172.4 | 153.4 | 149.2 | 142.2 | 291.0 |
| MG-1807/20261221T084856Z | 121.9 | 113.9 | 118.7 | 118.2 | 200.5 |
| MG-1807/20261221T123030Z | 72.2 | 74.0 | 72.8 | 70.8 | 111.6 |
| MG-1807/20261221T132511Z | 75.8 | 96.5 | 90.4 | 85.9 | 133.4 |
| MG-1807/20261221T143639Z | 80.1 | 89.1 | 87.3 | 84.3 | 158.9 |

Neither target was met in any of these gates.

## On this slot, the five tests together (`ctest -j 8`), builds and tests of other agents running, seconds

| run | code | census | _2 | _3 | _4 | catalog |
|---|---|---|---|---|---|---|
| 1, 2026-12-21 10:50 EST | before (42f462578f) | 141.1 | 143.1 | 138.1 | 133.2 | 166.3 |
| 2, 2026-12-21 12:26 EST | after (a3761ced8a) | 18.5 | 17.6 | 41.1 | 48.1 | 102.4 |
| 3, 2026-12-21 13:06 EST | after, with the four new bench tests | 60.8 | 61.7 | 97.5 | 63.9 | 175.6 |
| 4, 2026-12-21 13:53 EST | final code, in a run of 72 tests while a gate ran | 39.9 | 56.0 | 36.6 | 31.2 | 121.3 |

Run 2 has the same counts and the same census reports as run 1 (compared line by line; the only new line is the time).

Run 3 is the same code as run 2 with builds of other agents (read shortly after the run: 100% CPU load, 32 compilers, 3 builds); shard 3 and the
catalog miss their targets in it. The catalog's 983 child programs took 609 s together, so 4 at a time need at least 152 s
at that load. The longest: `bench run` with default parameters 83.6 s, `validity levels` 67.4 s, `critique counterfactual`
31.1 s, `validity metamorphic` 28.6 s. They now start first, so none of them is left alone at the end.

The run with the planted faults (13:45 EST, one case fewer in two tests, longest children first): 36, 35.6, 37.4, 33.2 s and
112 s. Its 982 catalog children took 434 s together, so 4 at a time need at least 108.5 s: starting the longest first leaves
3 to 4 s of waiting at the end.

## Result

- Kill census: under 70 s in slot runs 2 and 4, over it in run 3 (97.5 s).
- Catalog: over 90 s in **every** slot run (102.4, 175.6, 121.3 s). Target not shown to be met.
- Measured floor of the catalog: the time of its 983 child programs divided by 4, because at most 4 helpers may run at once
  (owner rule) and no case may be left out. In run 4 that is 466 s / 4 = 116 s, on a loaded machine. A single request, `bench run`
  with default parameters, took 58 to 84 s alone.
- **No gate has run this code yet**, and the acceptance is about a gate. The first gate that holds it gives the numbers of
  record; every slot number here was taken with other builds or a gate running.
