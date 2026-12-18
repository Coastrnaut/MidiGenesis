# Research: MG-3529

## R1. Where the ledger's reference text went

- Decision: the provider operations text of `docs/lab/reference/guides/provider-operations.md` now lives in
  `docs/guides/ai-composer.md`, section "Reference: Provider operations: budgets, resilience, local servers, privacy and
  audit". The lines the ledger names (an automatic change to a local model) are not present anywhere in `docs/guides`.
- Rationale: `git ls-files` has no `provider-operations.md`; a search of `docs/guides/*.md` for "automatic" next to
  "local", "model", "provider" or "fall" finds only statements that no automatic switch happens.
- Alternatives considered: restoring the reference file (rejected: the docs count cap and the fold decision).

## R2. The code and test that show each rule

- Decision: switch rule: `include/midigenesis/ai/online_offer.h` `requestSwitch` ("Automatic: always refused
  (offer.switch_refused)"), code `offer.switch_refused` (string in `src/ai/provider/online_offer.cpp`), test
  `tests/core_standalone/online_offer_check.cpp::switches` (CTest `core.online_offer`): every automatic switch between
  Claude, a compatible remote server and a loopback server is refused, the target never changes and a
  `switch_refused` announcement is added. Fallback rule: `fallback(FallbackReason r)` in the same header, test
  `::fallbackAnnounced`: every fallback reason moves to offline with one announcement naming the reason and the word
  "offline".
- Rationale: the guide fact check accepts `<file>::<function>` tests and checks that the symbol is in the file and the
  code is a string literal in src/ or include/.
- Alternatives considered: naming only `core.online_offer` (less precise; kept in the clarification as the runner).

## R3. Checks

- Decision: `docs.guide_ai_composer`, `docs.online_offer_policy`, `docs.jargon_check` (plus `docs.guide_facts_negative`
  as the planted-row proof of the fact check).
- Rationale: these read the guide; nothing else changes.
