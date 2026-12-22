# Contract: bundle neighbours check

| Test | Pass when |
|------|-----------|
| `backlog.cap_0502.ac06_replace_keeps_similar_folder` (provisional) | prints `bundle_neighbour_check: OK`; every neighbour's snapshot is unchanged after each failed replace (each written file and the swap) and after a successful replace; the planted `touch-neighbour` is reported; the colliding section names get two clip folders; the explicit list is refused with `duplicate name` |
