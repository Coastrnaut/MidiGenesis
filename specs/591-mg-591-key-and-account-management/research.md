# Research: MG-591 Key and account management

Source: S1043 Microsoft Learn, "CredDeleteW function (wincred.h)", read 2026-12-01. Existing: MG-169 credential store
decisions, MG-179 retention facts (Anthropic page checked 2026-11-30).

## R1 Proving deletion
- **Decision**: delete with the existing `WindowsCredentialStore::remove` (CredDeleteW, generic type) and read the
  target back; a credential still readable is a failure.
- **Rationale**: S1043: CredDelete removes the credential from the user's credential set and reports ERROR_NOT_FOUND
  when nothing exists; a read-back is an independent observation of the result.
- **Alternatives**: trusting the return value only (cannot tell a stale cache or a wrong target).

## R2 Privacy summary source of truth
- **Decision**: generate the text from `PrivacyPolicy` and the provider in mg_core; verify each statement against the
  real builder output.
- **Alternatives**: hand-written text in the page (drifts from the code; rejected).

## R3 Key test
- **Decision**: injected `KeyTester` (MG-587 seam); none wired → "stored but untested" (`key.no_tester`).
- **Alternatives**: a request to Claude from this feature (duplicates MG-587's validation and its consent handling).
