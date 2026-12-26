# Converge: MG-1320 (group 19, 2026-12-24)

- Date: 2026-12-24 (EST). Code commit 2aa444d084 (register and check), clarification 9df1fd6cab, on
  feat/group-19-studio-window. Logs: C:/GIT/MidiGenesis-tmp/group-logs/g19/t1.log (green), plants under
  C:/GIT/MidiGenesis-tmp/spec-handover/ (planted-1320-*.patch and their red logs).
- Outcome: DONE for the agent part (register, guard, listing, planted defects, review rules). The human review of each
  entry (FR-007's `reviewed` state) is the operator part: only a person sets it; all 11 entries are committed `pending`.
- Converge found the code moved since the spec-ahead run: the dialogs now open through `confirmRecipient(`
  (src/gui/consentdialog.cpp:83), two more consent sites exist (the Claude API box, src/gui/api_verb_transport.cpp:47, and
  the factory Ask and Run pages, src/gui/factory_ask_view.cpp:187, src/gui/factory_run_page.cpp:369), and the compiled
  text versions are 4 and 5 (include/midigenesis/workspace/consent_store.h:43-44). Recorded in the spec's 2026-12-24
  clarification; no FR id changed. No consent text of the product changed (FR-011).

| FR / SC | Entry point (file:line) | Test (labels) |
|---|---|---|
| FR-001, FR-002, FR-008, SC-004 register and listing | tests/resources/privacy/consent-entry-points.json; tests/core_standalone/consent_entry_points_check.cpp (listing) | backlog.cap_0034.ac01_enumerate_consent_flows (tier_gate) |
| FR-005, SC-001 every consent site registered, none stale | scan of src/ (lineHasMarker, scanSources) | backlog.cap_0034.ac01_enumerate_consent_flows |
| FR-003, FR-004, FR-006, FR-009, SC-002, SC-003 planted defects | ac02: default allow, focus on allow, allow primary, no explicit flag, text version 3, entry without a marker, removed entry, schema 2, unknown field | backlog.cap_0034.ac02_plant_preselected_consent |
| FR-007 review rules | ac03: pending, reviewed without date, self-review, independent review | backlog.cap_0034.ac03_independent_review_recorded |
| FR-010 no personal data | the register holds ids, flows and shown wording only | ac01 (closed objects) |
| FR-011, SC-005 consent behaviour unchanged | no product file changed | the consent tests of the gate tier |

Planted faults in product code (each red under ac01, green after revert): planted-1320-new-site-unregistered (a consent
dialog site added to src/gui/notification_area.cpp: `consent.entry.unregistered`), planted-1320-entry-site-removed (the
Claude Code grant call of src/gui/cli_send_preview.cpp renamed: `consent.entry.stale gui.claude_code_consent`).

Acceptance (research template):

```
PATH      command: mg_core_tests consent_entry_points_check ac01 <repo root>  (an operator guard; no product PATH, rule 4 n/a:
          the feature is the guard itself)
INPUT     the committed register and src/ as it is
SEES      11 listing lines "<id> route=... default=decline focus=... order=... review=pending", "pending: 11 of 11",
          "consent_entry_points_check: OK"
STORED    nothing (reads the repository only)
KILL      not applicable (nothing stored, nothing paid)
NOT       a consent site without an entry (planted-1320-new-site-unregistered) prints
          "consent.entry.unregistered src/gui/notification_area.cpp" and exits 1
TEST      backlog.cap_0034.ac01_enumerate_consent_flows, ac02, ac03 (gate tier)
```
