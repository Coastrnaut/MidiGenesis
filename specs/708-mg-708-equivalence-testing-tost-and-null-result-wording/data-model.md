# Data model: MG-708

- **TOST result** (dict): `kind` (paired_location | paired_proportions | proportions | correlation), `margin` (> 0, unit
  of the estimate), `estimate`, `interval90`, `interval95`, `p_lower` (H0: effect <= -m), `p_upper` (H0: effect >= m),
  `p_tost` (max of the two; None for the interval-only proportion forms), `p_difference` (None where the 95% interval
  decides), `equivalent`, `different`, `outcome` (one of `difference`, `equivalent within +/-m`,
  `difference but within margin`, `inconclusive`), `method`, `n`, `reason` (when not estimable).
- **Entry.margin**: float or None (first positive number within 12 characters after `margin` in the null branch).
- **Wording violation**: {file, line, rule (phrase | significant | null_margin | null_mde), text}.
