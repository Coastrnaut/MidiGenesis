# Contract: E31 result (MG-788)

`analyze(ctx)` returns the runner result object:

- `outcome`: support | null | contrary | not_estimable (`not_run` comes from runner refusals only).
- `reason` (not_estimable; "the build has no cross-track link command" while the plan's blocker stands),
  `coverage` (per album brief x seed x arm status), `limitation` (the primary detector is held out from the loop's
  objective but shares its detector library; not an independent detector).
- `primary` (when measurable): {metric, estimate (HL shift A - B), interval (95% percentile bootstrap), method, p_raw
  (one-sided, A above B; the only p on the primary), n_units (album briefs), mde, mde_note, excluded_related}.
- `secondary`: {sensitivity_with_related, order_percentile {B_classic_v1, A_chosen}, conformance {A, B, C},
  diversity {A, C, lower_bound, margin 0.05, non_inferior}, duplicates_per_album {A, B, C}, evaluations_used {A}}.
- `secondaries`: [{id, estimate, interval, method, p_raw, n_units} for B-C, A-C, A-B.contour]; raw p only, no
  adjusted value (MG-709; Holm within the entry runs once in R6-090).
- Contrary: HL shift < 0 with the 95% interval entirely below 0.
- Files in the run folder: albums.json (briefs, related_by_construction flags), conformance.json, orders.json; songs
  kept under songs/<arm>/ per the runner's song rule.
