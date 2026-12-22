# Research: MG-1320

## R1 Where the register lives
- Decision: tests/resources/privacy/consent-entry-points.json, schema `mg.consent.entry_points/1`.
- Rationale: it is a review record checked by a test; no product build or runtime may read it (clarification 3).
- Alternatives: docs/lab (not checked by CTest, and engineering-owned docs are capped); compiled into mg_core (makes a
  review record part of the product, rejected).

## R2 Finding consent call sites
- Decision: a fixed marker list searched in src/**/*.cpp and src/**/*.h: `ConsentDialog dlg(`, `ConnectClaudeDialog`
  construction, `.grant(` / `->grant(` on a consent store, `recordProvider(`, `recordSongConsent(`, `writeConsent(`,
  `recordConsent(`. The defining files (src/gui/consentdialog.cpp, src/qt/consent.cpp, src/workspace/consent_store.cpp,
  src/ai/factory/factory_run.cpp, src/qt/claude_connect_service.cpp, src/qt/cli_studio_route.cpp) are listed in the register's `definitions` array and are not entry
  points. A marker in any other file must belong to an entry's `sources`.
- Rationale: today's hits (mainwindow, provider_studio, composer_session, ai_connection, studio_shell,
  connect_claude_dialog, claude_connect, cli_send_preview, studio_provider, factory_batch_cli) are exactly the entry
  points; a new grant site fails. A file may belong to several entries (ai_connection.cpp opens both dialogs).
- Note: src/gui/ai_connection.cpp:83 has a check-only `recordConsent` stub that stores nothing; it is covered by the
  file's existing entries.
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
- Decision: `keyboard_order` lists control ids in focus order as laid out; `initial_focus` names the control focused when
  the entry opens; `prominence` maps each control to `primary`, `equal` or `secondary`. Rule: initial_focus != the allow
  control and rank(allow) <= rank(decline) with primary > equal > secondary. Consent dialog: decline added before allow
  (consentdialog.cpp:54-55), default and focused (primary). Connect Claude: Cancel before Connect (:91-92), both `equal`,
  no default. Claude Code box: QMessageBox lays out Allow (AcceptRole) before Do not allow on Windows, but
  `setDefaultButton(deny)` (cli_send_preview.cpp:179) gives deny the focus.
- Alternatives: requiring decline before allow in focus order (rejected: the platform orders message-box buttons by
  role, so the rule would flag a correct box and push code away from platform conventions).

## R5 Wording and text version
- Decision: window entries name `text_constant` `consent_text` (kConsentTextVersion 1) or `local_consent_text`
  (kLocalConsentTextVersion 2, set in src/qt/providersettings.cpp:325); the check compares `text_version` with the
  compiled value. The Claude Code box has no version constant; its route stores sha256 of the wording with each grant
  (cli_studio_route.cpp:251), recorded as `wording_hash`. Wording is the shown English text, copied from the source. CLI
  entries record `explicit_flag` and `text_constant` `none`.

## R6 Planted defects
- Decision: built in memory from the loaded register (copy, change one field) so no extra planted files drift; the
  preselected plant sets `gui.consent_dialog.main_window` `default_action` to `allow`; the run must report exactly that
  id with `consent.entry.preselected`.

## R7 Review independence
- Decision: `author_role` and `review.reviewer_role` from {engineering, research, music, pm, owner}; reviewed needs
  reviewer_role != author_role, `date` YYYY-MM-DD, `outcome` accepted|changes_needed. Agents commit `pending` only;
  the check cannot tell who edited the file, so the rule is also stated in the register header and the spec (FR-007).
