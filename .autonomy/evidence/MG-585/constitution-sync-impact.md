# Constitution sync impact report (MG-585, speckit-constitution, 2026-12-01)

Kept out of the constitution file itself (the workflow says the report is removed before the amended file is committed).

- Version change: 2.1.0 -> 2.2.0 (MINOR: principle III materially expanded; no principle removed).
- Modified principles: III. Modular Engines and Safe Optional Integrations ("Offline is default." replaced by the
  online-offer default and its five safeguards plus "reopening never contacts a provider").
- Added sections: none (an amendment note paragraph in Governance).
- Removed sections: none.
- Unchanged: principle II (the core still works fully offline), scope line counts (owned by MG-582).
- Templates: `.specify/templates/*` read the constitution at runtime; none references "Offline is default" (no edit).
- Dependent docs updated by MG-585: docs/guides/privacy-security.md, provider-operations.md, ai-composer.md,
  docs/release/offline-regression.md. CLAUDE.md already carries the owner amendment (lead-owned, not edited).
- Deferred TODOs: none.
