# MG-591 Key and account management: research notes

Source (read-only page read on 2026-12-01): **S1043** Microsoft Learn, "CredDeleteW function (wincred.h)". Reused:
MG-169 credential-store decisions (Windows Credential Manager, generic credentials), MG-179 retention facts (provider
documentation read 2026-11-30, shown with source and date), MG-487 default payload policy.

| Decision | Basis | Alternative rejected | Test |
|---|---|---|---|
| Delete with CredDeleteW, then read the target back; a readable entry is a failure | S1043: deletes the credential from the user's credential set; ERROR_NOT_FOUND when there is none | trusting the return value alone | `test_ai_account` removalDeletesTheCredentialManagerEntry (real store, fake target), removeKeyReportsLeftovers |
| "What is sent and to whom" generated from the payload policy in mg_core | one source of truth with the request builder (MG-179/MG-488) | hand-written page text (drifts) | `core.privacy_summary` (each statement against minimalScoreContext/redactText) |
| Key test through an injected tester (MG-587 seam); "stored but untested" without one | MG-587 owns the validation against the models list and its consent handling | a second Claude request path here | `test_ai_account` testKeyUsesTesterAndRedacts |
| Key only in the credential store; password echo; cleared input; redaction with the key | CLAUDE.md (secure Windows credential storage, redacted logs) | keeping the key in the widget | `test_ai_settings_page` outcomesArePostedAndKeyNeverShown |

Limitations:

- The real-store test writes and deletes one fake credential under a unique `MidiGenesis/test/mg591-<uuid>` target in
  the current user's Credential Manager; it never touches `MidiGenesis/claude-api-key`.
- Retention facts are the MG-179 snapshot (checked 2026-11-30); the page shows the source and date, not a live read.
