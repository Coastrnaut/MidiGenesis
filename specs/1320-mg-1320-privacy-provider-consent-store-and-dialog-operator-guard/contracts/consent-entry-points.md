# Contract: consent entry-point register and check (MG-1320)

## Program
`mg_core_tests consent_entry_points_check <mode> <repo-root>`

| Mode | Does | Pass line |
|------|------|-----------|
| ac01 | validates the committed register, scans src/ for consent markers, prints the listing | `consent_entry_points_check: OK` |
| ac02 | runs each planted defect in memory; each must give exactly its expected code and subject | `consent_entry_points_check: OK` |
| ac03 | review rules on planted entries (pending ok, incomplete reviewed fails, self-review fails, complete review passes) | `consent_entry_points_check: OK` |
| list | prints the listing only (read-only), exit 0 | none |

Exit codes: 0 ok; 1 a check failed (findings printed); 2 usage or unreadable root.

## Listing line (ac01 and list)
`<id> route=<route> default=<default_action> focus=<initial_focus> order=<keyboard_order joined by '>'> review=<state>` then
`pending: <n> of <total>`.

## Added fields (2026-12-25)
- `controls`: one decline and one or more `allow` controls in a window entry; every allow control is checked.
- `later_focus`: optional list of `{when, control}`, the focus the window sets by itself later; never an allow control.
- `other_texts`: `{text_constant, text_version, shown_for}`; the five network consent dialog entries record
  `local_consent_text` and `lan_consent_text`, compared with the compiled numbers.
- `consent.entry.stale` is also given for a control or a command that is not in the code.

## Window test
`test_mg1320_consent_windows` opens each window without a screen and uses real key presses: first focus, Tab order and wording
as recorded; Space, Enter or Escape as the first key press gives no consent.

## Codes
`consent.entry.register`, `consent.entry.preselected`, `consent.entry.order`, `consent.entry.prominence`,
`consent.entry.wording`, `consent.entry.unregistered`, `consent.entry.stale`, `consent.entry.review`,
`consent.entry.review_not_independent`.

## Consent markers (src/ only)
`ConsentDialog dlg(`, `ConnectClaudeDialog` construction, a `grant(` call whose line names `consent` or `ConsentScope`,
`recordProvider(`, `recordSongConsent(`, `writeConsent(`, `recordConsent(`. Files in `definitions` are skipped.

## Registered entries (initial)
`gui.consent_dialog.main_window` (mainwindow.cpp), `gui.consent_dialog.provider_studio`,
`gui.consent_dialog.composer_session`, `gui.consent_dialog.ai_connection`, `gui.consent_dialog.studio_shell`,
`gui.connect_claude`, `gui.claude_code_consent`, `cli.studio_consent_record`, `factory.batch_consent` (9). All
`review.state` = `pending`.

## Privacy
No outbound connection, no credentials, prompts, names, e-mail or personal paths; reads only the repository.
