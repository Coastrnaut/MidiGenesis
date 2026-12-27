# Research: MG-1364

- Decision: MidiGenesis's own resend key, not a provider idempotency header. Rationale: the product's routes use no
  provider idempotency or status endpoint; inventing one would be an unverified claim. Alternatives: a header (not
  verified for the provider; not sent).
- Decision: the audit lives in `PrivacyFilteredProvider` because every remote request already passes it. Alternatives:
  per-route checks (could be forgotten).
- Decision: default declaration = all serialised fields. Rationale: no current request may be refused (replay rule).
- Decision: loopback guard as a source scan, since the product opens no socket. Alternatives: runtime port scan (flaky,
  needs network).
- Decision: AC-5 and AC-6 are tests of passed guards (MG-493, MG-1358); no behaviour change.
