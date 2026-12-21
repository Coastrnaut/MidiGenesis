# Contract: the check of model names

Input: the name of an output and its JSON. Output: a list of findings, empty when all is well.

- An object with a served field (`model_served`, `served_model`) needs a pinned field (`model_pinned`, `pinned_model`,
  `requested_model`), and the other way round.
- An object with `model` and one of `stop_reason`, `usage` or `tokens` describes a call: it needs `pinned_model`.
- A pinned field counts as present when it is empty text. A served field of an accepted call (`outcome` or `state` "ok")
  must not be missing.
- Objects without such fields are walked through and not judged: settings and plans are not calls.
- The findings hold field names and places only, never values.
