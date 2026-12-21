# Contract: the check of model names

Input: the name of an output and its JSON. Output: a list of findings, empty when all is well.

- An object with a served field (`model_served`, `served_model`) needs a pinned field (`model_pinned`, `pinned_model`,
  `requested_model`).
- An object with one of these pinned fields and no served field is reported when it describes an accepted call (`outcome`
  or `state` is "ok" or "replied"), or when it has neither of those two fields. A failed call has nothing to report.
- An object with `model` and one of `stop_reason`, `usage` or `tokens` describes a call: it needs `pinned_model`.
- A field counts as present when it is empty text.
- Outputs from before MG-3798 are reported as incomplete.
- Objects without such fields are walked through and not judged: settings and plans are not calls.
- The findings hold field names and places only, never values.
