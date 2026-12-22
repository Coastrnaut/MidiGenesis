# Research: MG-2798

## R1 Is the blocked Qwen row still shown?
- Decision: no; it was removed with the models/ folder on 2026-12-03 (02e3566725, owner decision). The residual is a named test.
- Alternatives: add a "Local Qwen" status row (rejected: new control needs UX catalogue entries and duplicates the provider choice).

## R2 How is "reverted to MG-117" planted?
- Decision: add back, as a child of the dock in the test, a table with the MG-117 headers `Entry, Kind, Supported, License status`
  and one row `qwen ... | blocked: license not approved`; the oracle must reject the dock.
- Rationale: the exact structure the removed code built (see the 02e3566725 diff).

## R3 Credentials and settings
- Decision: a small in-memory `CredentialStore` subclass in the test and a QTemporaryDir ini file.
- Rationale: never touch the person's credential store or settings.
