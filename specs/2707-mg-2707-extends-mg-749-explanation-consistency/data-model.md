# Data Model: MG-2707

| Entity | Fields | Rules |
|--------|--------|-------|
| ReclassifiedBar | metric, bar (1-based), value, reference_before, reference_after, flagged_before, flagged_after, explanation | both local values known, |before - after| <= 0.005, flagged_before != flagged_after, both references known |
| Round record additions | reclassified (array <= 64), reclassified_total (int >= 0) | written only when total > 0; read as empty/0 when absent |
