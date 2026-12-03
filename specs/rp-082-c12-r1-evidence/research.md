# Research decisions: RP-082 (C12-R1)

## D1 Verification order
- **Decision**: identity (OpenAlex by arXiv ID or DOI; Crossref for DOIs) → cached PDF in `docs/pdf/` and sha256
  compare → read the locator in extracted text → decide (link, contrary, both, or drop) → merge.
- **Rationale**: cheapest failure first; the brief requires all three checks before merging.
- **Alternatives**: trusting the scout (rejected: own check required).

## D2 Directness and music_domain
- **Decision**: LLM-application definition (lead decision for C10-C12). LLM cost studies (Persistent Billable State,
  OverThink, CoIn, Cost of Dynamic Reasoning, Budget Boundary Effects) → `direct` if the mechanism (cost not bounded
  by the model, caller-side caps) is measured on LLM calls; the tokenizer-cost study (EMNLP 2023) → `indirect` (price
  heterogeneity, no cap mechanism). All `music_domain: false`.
- **Rationale**: review labels win where present; none of these candidates has a review label yet.

## D3 Preprint/published pairs
- **Decision**: CoIn, HPCA 2026 and EMNLP 2023 records keep the DOI as `work_key` and the arXiv ID in `arxiv`; the
  `limitations` field states that the arXiv text was read; numbers checked against the read text.
- **Alternatives**: arXiv work key (rejected: published version preferred per worker brief).

## D4 Budget Boundary Effects (shared with C12-R4)
- **Decision**: verify once here and record the verification row in `verification.md`; for C12-R1 merge it as a link
  (a cumulative cap inside an attempt is a caller-side cap the model does not respect) and add a `contrary` entry
  (strict stopping paid for unusable prefixes; an advisory cap did as well at similar cost).

## D5 Contrary placement
- **Decision**: Do NOT Think That Much (scout-contra) → `contrary` with bearing "token use hard to predict before
  dispatch, so reservations over-reserve or truncate".
- **Rationale**: it argues against pre-dispatch reservation precision, not against caller caps as such.

## D6 Redundancy screen
- **Decision**: a verified candidate is merged unless its finding duplicates a counted link without adding a new
  method or setting; such a candidate is screened out with reason "redundant".
- **Expected**: none redundant (attack settings, billing audit, infrastructure trace and tokenizer study are distinct).

## D7 Argument note
- **Decision**: <= 4 sentences: (1) costs are large and heterogeneous (FrugalGPT, Kapoor, Cost of Dynamic Reasoning
  and tokenizer study, pending re-review); (2) models do not bound their own spend (Han, L1; OverThink and Persistent
  Billable State pending re-review), so caller-side accounting and caps are needed; (3) host-side budgets contained
  the billable-state attacks (pending re-review); (4) concession: provider max_tokens bounds one call, caps rarely bind
  for strong models (BATS), reasoning length is hard to predict (Do NOT Think That Much), strict caps can waste
  billed prefixes (Budget Boundary Effects).
