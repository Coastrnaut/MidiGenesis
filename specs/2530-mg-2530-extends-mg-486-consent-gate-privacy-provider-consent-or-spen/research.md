# Research: MG-2530 part 1

## R1 Where the confirmation is recorded
- Decision: an optional `rights` field on the provider grant of the shared consent store, written only when set.
- Rationale: the consent record is what the person and audit read; the MG-1196 `text_version` field shows the same
  optional-field pattern that keeps existing files byte-identical.
- Alternatives: a separate rights file (MG-3449's send-rights.jsonl) - rejected: the AC asks the consent to record it,
  and MG-3449 states it changes no consent file.

## R2 Statement id
- Decision: `send-rights-v1`, the MG-3449 statement; the check asserts both constants are equal.
- Alternatives: a new consent-only statement - rejected (two texts for one question).

## R3 Rule placement
- Decision: `consentCoversMaterial(grant, imported)` in mg_core; the Qt facade calls it for persistent grants and the
  same comparison for session grants.
- Rationale: testable without Qt; the planted reverted rule is the MG-486 behaviour (always true).

## R4 Refusal
- Decision: failure kind ConsentRequired, code `consent.rights_required`, nothing sent; the request count of the
  loopback fake stays 0.
