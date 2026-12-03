# Research decisions: RP-083 (C12-R2)

## D1 Verification order
- **Decision**: identity (OpenAlex by arXiv ID) → cached PDF sha256 → locator read → decide → merge.

## D2 Directness and music_domain
- **Decision**: per-tenant or per-agent allocation tested on LLM serving → `direct` (LLM-application definition);
  `music_domain: false` for all three.
- **Rationale**: lead decision for C10-C12; no review label yet for these items.

## D3 Wording discipline (lesson from FairServe review)
- **Decision**: each finding names its setting (real system vs simulator vs trace replay; testbed size) and separates
  measured results from motivation; a scout sentence that states motivation as a result is corrected from own reading
  and logged in `verification.md`.

## D4 Latency versus spend
- **Decision**: insulation of service quality (TTFT, slowdown) under another consumer's overload passes the why test
  for "shares insulate consumers"; `limitations` records that spend shares were not measured.

## D5 Closure reporting
- **Decision**: report "counted 2, merged N (awaiting re-review)"; do not write any count as closed. FairServe's
  rewording (already applied by f274dff4) is checked, not redone.

## D6 no_direct_search
- **Decision**: only if 0 of 3 candidates verify as direct; then >= 6 queries over OpenAlex and Crossref (for example
  "multi-tenant LLM serving fairness isolation", "per-user quota LLM inference", "LLM API rate limit per tenant",
  "agent budget sharing LLM", "token quota fairness LLM", plus one `cites:` chaining step from Sheng et al.), tagged
  `RP-083 no-direct`.

## D7 Argument note
- **Decision**: <= 4 sentences: (1) proportional shares insulate (Waldspurger and Weihl) and a fair LLM scheduler
  protects well-behaved clients (Sheng et al.); (2) LLM-serving studies (pending re-review) show one heavy tenant
  degrades others and per-tenant entitlements or admission bound the damage; (3) together: per-consumer shares
  insulate; (4) concession: fixed per-user limits throttle benign users and waste tokens mid-interaction (FairServe,
  Sheng Sec 2.2), and request-count limits ignore per-request cost, so shares must be cost-aware and checked before a
  multi-call step.
