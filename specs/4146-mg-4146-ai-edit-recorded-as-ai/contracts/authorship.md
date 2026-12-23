# Contract: authorship of applied AI work (MG-4146)

- `studio revision show` of an applied AI version: `author_type` "user", `operation` "approval", `provider`
  `{"profile": "candidate.ai_verb", "model": "<label>"}` (unchanged command; the values are new).
- `studio export --ai-provenance` (mid, musicxml, package): `marked` true with `models` listing the label; `unknown-model`
  is listed as "unknown model". A song whose only applied candidates are offline variants: `marked` false,
  reason `no_model_written_version` (unchanged).
- Piano roll: notes added or changed by such a version are marked AI; notes of an old approval whose candidate is gone are
  marked "?".
- Label rule: printable ASCII without space, `@` or backslash (others become `-`), at most 128 bytes; a key-like or empty
  label becomes `unknown-model`.
