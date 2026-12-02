# MG-591 Key and account management: evidence

- `red-core.log`, `red-test_ai_account.log`, `red-test_ai_settings_page.log`, `red-test_ai_connection_wiring.log`:
  red runs against stubs (core check failed; 6/6, 5/5 slots failed; wiring 1 new slot failed, the 3 MG-590 slots
  passed).
- `green-core.log` (`privacy_summary_check: OK`), `green-test_ai_account.log` (8/8), `green-test_ai_settings_page.log`
  (7/7), `green-test_ai_connection_wiring.log` (6/6).
- `full-release-suite.log`: full Release build and suite, 997/997 (includes `ux.capability_map` with the new rows,
  every `governance.*` / `docs.*` test, `test_credentials`, `test_privacy`, the studio suites).
- `core-release-suite.log`: Qt-free core Release build and suite, 448/448 (includes `core.privacy_summary`).
- `research-check.log`: OK with S1043.

Credential removal: `test_ai_account removalDeletesTheCredentialManagerEntry` writes a fake key ("sk-ant-fake-...")
under a unique `MidiGenesis/test/mg591-<uuid>` target in the real Windows Credential Manager, removes it through
`AiAccountService::removeKey` and reads the target back with the same and with a fresh store (nothing found); cleanup
removes leftovers. The person's `MidiGenesis/claude-api-key` entry is never touched.

Privacy statement: `core.privacy_summary` runs the real request builder (`minimalScoreContext`, `redactText`) for each
policy value and checks every generated statement against it; the page shows the generated text verbatim
(`test_ai_settings_page privacyTextFollowsProvider`).

Not done here: the key check against Claude (MG-587, parallel) — the page uses the `KeyTester` seam and says "stored but
untested" without it; no request was sent to Anthropic or to LM Studio. The spec directory was created with
`create_new_feature.py --number 591` (no Round 4 ledger records for the binder).

- `post-merge-targeted.log`: after `git merge main` (MG-582 bootstrap and the Round 4 ledger extend), 107/109 of the governance/docs/ux selection plus the MG-589..591 suites. `ux.studio2_first_song` failed once under host load and passed on rerun; `governance.ledger_extend_negative` fails in `test_pre_extend_valid_with_round4_planned` ('current feature invalid'): it comes from main's ledger/tooling state (this branch changes no ledger script or the ledger), for the lead.
