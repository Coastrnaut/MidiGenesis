# Research: MG-566 Provider consent and privacy race

Sources: S924 (GDPR Articles 7(3) and 5(1)(c), new), S435 and S438 (ICO consent and data minimisation guidance,
reused). Notes in docs/round3/research/mg-566-provider-consent-and-privacy-race.md.

## R1 Withdrawal semantics
- Decision: withdrawal stops every new transmission immediately and cancels the running one; completed results stay.
- Rationale (S924, S435): withdrawing must be as easy as giving consent and does not undo what was lawfully done before;
  deleting finished work would destroy the person's music.
- Alternatives: finish queued work first (rejected), discard completed results (rejected).

## R2 Counting transmissions
- Decision: a loopback scripted server plus the process-wide transport counters (MG-292), with the real adapter and
  transport, so the gate under test is the production gate.
- Alternatives: a scripted adapter below the gate (rejected: would skip the transport and its embedded checks).

## R3 Minimization
- Decision (S924 Art. 5(1)(c), S438): the transmitted body must equal the preview and carry only the request fields with
  secrets, paths and e-mail addresses redacted.
