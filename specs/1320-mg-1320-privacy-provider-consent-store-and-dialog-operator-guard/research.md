# Research: MG-1320

## R1 Where the register lives
- Decision: tests/resources/privacy/consent-entry-points.json, schema `mg.consent.entry_points/1`.
- Rationale: it is a review record checked by a test; no product build or runtime may read it (clarification 3).
- Alternatives: docs/lab (not checked by CTest, and engineering-owned docs are capped); compiled into mg_core (makes a
  review record part of the product, rejected).

## R2 Finding consent call sites
- Decision: a fixed marker list searched in src/**/*.cpp and src/**/*.h: `ConsentDialog dlg(`, `ConnectClaudeDialog`
  construction, `.grant(` / `->grant(` on a consent store, `recordProvider(`, `recordSongConsent(`, `writeConsent(`.
  The defining files (src/gui/consentdialog.cpp, src/qt/consent.cpp, src/workspace/consent_store.cpp,
  src/ai/factory/factory_run.cpp definition line) are listed in the register's `definitions` array and are not entry
  points. A marker in any other file must belong to an entry's `sources`.
- Rationale: today's hits (mainwindow, provider_studio, composer_session, ai_connection, studio_shell,
  claude_connect_service, studio_provider, factory_batch_cli) are exactly the entry points; a new grant site fails.
- Alternatives: parsing C++ (heavy, rejected); listing files by hand without a scan (misses new sites, rejected).
- Note: `options.permissions.grant("project.mutate")` in src/cli_ws/mcp_main.cpp is an MCP permission, not provider
  consent; the marker for `.grant(` matches only when the line also names `consent` or a ConsentScope, so it is excluded.

## R3 Default action versus scope default
- Decision: record `default_action` (what Enter, Escape, close and no input do) separately from `scope_default`. The
  consent dialog preselects the scope "Allow for this session only" (consentdialog.cpp:36) but its default button is
  "Do not allow" (consentdialog.cpp:50); that is allowed. Connect Claude: no default button (connect_->setAutoDefault
  false, :88), Escape and Cancel close without consent.
- Rationale: matches the spec edge case; a preselected scope grants nothing until Allow is pressed.

## R4 Order and prominence
- Decision: `keyboard_order` lists control ids in focus order; `prominence` maps each control to `primary`, `equal` or
  `secondary`. Rule: index(decline) <= index(allow) and rank(allow) <= rank(decline) with primary > equal > secondary.
  In the consent dialog decline is added before allow (consentdialog.cpp:54-55) and is the default (primary).
  Connect Claude: Cancel before Connect (:91-92), both `equal`.

## R5 Wording and text version
- Decision: window entries name `text_constant` `consent_text` (kConsentTextVersion 1) or `local_consent_text`
  (kLocalConsentTextVersion 2, set in src/qt/providersettings.cpp:325); the check compares `text_version` with the
  compiled value. Wording is the shown English text, copied from the source. CLI entries record `explicit_flag`.

## R6 Planted defects
- Decision: built in memory from the loaded register (copy, change one field) so no extra planted files drift; the
  preselected plant sets `gui.consent_dialog.main_window` `default_action` to `allow`; the run must report exactly that
  id with `consent.entry.preselected`.

## R7 Review independence
- Decision: `author_role` and `review.reviewer_role` from {engineering, research, music, pm, owner}; reviewed needs
  reviewer_role != author_role, `date` YYYY-MM-DD, `outcome` accepted|changes_needed. Agents commit `pending` only;
  the check cannot tell who edited the file, so the rule is also stated in the register header and the spec (FR-007).
