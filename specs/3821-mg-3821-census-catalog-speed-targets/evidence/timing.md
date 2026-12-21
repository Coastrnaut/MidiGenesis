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

Run 2 has the same counts and the same census reports as run 1 (compared line by line; the only new line is the time).
