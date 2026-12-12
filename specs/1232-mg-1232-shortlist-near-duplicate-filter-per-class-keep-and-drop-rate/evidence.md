# Evidence: MG-1232 (slot-1 Release build, 2026-12-12)

- `catalog.lab_shortlist_classes` passed; `catalog.lab_shortlist_classes_planted` (threshold 1.01) passed by reporting
  `inversion pair kept: no (FAIL)` and `shortlist classes: FAIL (inversion pair not kept)`; `--threshold x` exits 2.
- Measured classes (threshold 0.200): anchor kept; octave_up and octave_down dropped (distance 0.000); up_fourth kept
  (distance 1.000, reported as `filter miss: up_fourth kept at distance 1.000`: the MG-253 descriptor uses pitch
  classes relative to the tonic, so a fourth transposition is not a near-copy for it); inversion and retrograde kept.
  near-copy keep_rate 0.333 drop_rate 0.667; distinct keep_rate 1.000 drop_rate 0.000.
- `catalog.discovery_lab` passed: the lab's shortlist ids are unchanged in all eight cycles (shortlistAdmits gives the
  same decisions as the old inline loop).

- Converge (2026-12-12): converged; every FR/SC and contract line traced to code and a passing test; tasks.md unchanged.
