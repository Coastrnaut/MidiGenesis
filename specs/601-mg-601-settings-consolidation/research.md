# Research: MG-601 Settings consolidation

No new external source: the design follows the MG-584 information architecture (section 2.6, Settings homes in the
catalogue) and the MG-583 decisions in docs/round4/research/onboarding-and-ia.md; Round 3 sources S723 (consistency)
and S381 (progressive disclosure) apply.

## D1. Bind to commands instead of copying setting logic

- Decision: check boxes and radio buttons trigger the window's existing checkable QActions and show their state.
- Rationale: one authority per setting; menu and window cannot disagree; no second store.
- Alternatives: a settings model with its own persistence (two writers of the same key).

## D2. Lazy pages

- Decision: pages are created by factories when their section is first shown.
- Rationale: the MG-591 page treats being opened as the request to look for a local model; creating it at start would
  probe loopback without the person asking. Moving the providers dock content only on first show keeps every Round 3
  dock test unchanged until the person opens Settings > AI.

## D3. One AI settings path

- Decision: `AiConnectionWiring::openAiSettings` opens Settings > AI when a Settings window exists and returns that page.
- Rationale: "no duplicate settings paths"; the MG-591 tests keep their contract (one page per window).

## D4. Search

- Decision: all-words, case-insensitive substring search over label, description, keywords and section label, in
  table order; an empty query finds nothing.
- Rationale: predictable and testable; the keywords carry synonyms (colour/color, key/api).
