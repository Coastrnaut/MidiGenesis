# Research: MG-3655 Claude API route for Create

## R1 Where the route's logic lives
- Decision: a Qt-free `ApiVerbRoute` in mg_core over `ai::ModelProvider`.
- Rationale: MG-3656 (batch runner) and MG-3659 (per-song record) need the same consent, reservation, record and stop
  rules without Qt; the GUI only adapts it to the MG-3589 `VerbTransport` seam.
- Alternatives: putting the rules in the GUI transport (not reusable by the factory); extending `CliStudioRoute` (Qt,
  CLI-specific guard).

## R2 Key pinning
- Decision: refuse a chain whose layers include `key_ring` (`route.api.key_ring`); record the pinned key label given
  by the caller (`studio` for the studio's single stored credential).
- Rationale: the key ring's preflight rolls over to the next key on its own (src/ai/keys/key_ring.cpp); a route that
  must never switch keys cannot sit on it. The studio's Claude connection uses exactly one stored key.
- Alternatives: a ring layer pinned to one label (no such mode exists; would change MG-871); reading the key to
  fingerprint it (forbidden: no secret-derived values).

## R3 Budget reservation
- Decision: one MG-1079 journal at `claude-api/budget-journal.jsonl`, pot `create`, header caps very large, and the
  current cap passed as `potCapMicros` on each reservation (the stricter applies). `reserveAndDispatch` before the send;
  `settle` once after (`charged` with the priced usage, `spend_refused`, `rate_limited`, `not_sent` for failures before
  contact, `uncertain` otherwise).
- Rationale: the person can change the cap between calls; a fixed header cap would freeze the first one.
- Alternatives: the chain's in-memory budget only (not durable, lost on a crash).

## R4 Worst case
- Decision: `estimateInputTokensUpperBound` of the one-turn request plus the answer limit as output tokens, priced with
  `estimateCost` from the studio price table; unknown price refuses (`route.api.unpriced`).

## R5 Call record
- Decision: `mg.studio_api_call/1` JSON lines per project: an `open` line flushed before the send and a `close` line
  after. The scan lists open lines without a close as uncertain. Call ids `api-call-<n>`, numbered over all projects.
- Rationale: a crash between the two lines leaves evidence; the route never resends (CLAUDE.md).

## R6 Consent per song
- Decision: `consent.json` per project (`mg.studio_api_consent/1`: model, cap micros, key label, time). It covers a send
  only when model, cap and key label are equal. The GUI asks on the GUI thread before the first send of a song.
- Rationale: the factory proposal asks consent per project naming the model and the cap; the provider-level consent of
  the studio connection stays as it is.

## R7 Named verb routes
- Decision: the seam keeps one test override (`setVerbTransportSource`) and adds named routes; `currentVerbTransport()`
  returns the transport of the first chosen route in the order cli, api (null when that route is chosen but not
  available), so no chosen route falls to another.
- Rationale: both routes can be configured at once; the person's Claude Code choice is explicit and wins; a missing
  Claude Code must refuse, not use the API (no silent switch).

## R8 Pooling
- Decision: the arm label is `<route>/<sheet>/<model>`; `checkArmsNotPooled` refuses records with more than one label
  (`gen.arms_mixed`). Records without an `arm` field take `route` (or `cli` for `mg.studio_cli*` schemas).

## R9 Entry point
- Decision: add `ProviderEntryPoint::StudioVerbApi` named `studio_verb_api`; the studio builds a separate cached chain
  for it so the compose chain is not rebuilt.
