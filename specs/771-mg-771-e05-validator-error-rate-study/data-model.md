# Data model: E05

- Item: {id "<class>-<i>", class, label invalid|valid, song, seed, sha256, lint_exit, lint_code, internal (bool),
  apply_exit, apply_code (invalid only), status observed|excluded}.
- items.json: the item list (no MGL text).
- per-class.json: {classes: [{class, label, n, observed, passed, rejected, internal, excluded, rate, wilson}],
  patch_path: {n, visible, rate, wilson, invisible}}.
- result: outcome; primary {metric, estimate, interval, p_raw, mde, n, k, support_raw}; secondary {false_reject,
  internal_rejects, patch_path, classes}; coverage (not_estimable).
