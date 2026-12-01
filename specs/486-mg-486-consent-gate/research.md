# Research: MG-486 Consent gate

Sources are registered in docs/research/sources.json and source-register.md (S435). MG-171 research (consent before
contact) stays the basis; see specs/171-*/research.md.

## Decision 1: one rule, no status-check exemption
- Decision: `consentRequired(kind, remote, policy, action)` is the only rule. The action (generate, status check, model list) never exempts.
- Rationale: S435 (ICO, "How should we obtain, record and manage consent?") says consent must be specific to each purpose and cannot be assumed from silence or defaults. A status check still sends the destination a request, so treating it as exempt would assume consent.
- Alternatives: exempt status checks because they carry no musical data (rejected: they still reveal the user's address, model choice and activity to the destination).

## Decision 2: loopback exemption as an explicit setting, default exempt
- Decision: `LoopbackConsent {Exempt, Require}`, default Exempt (MG-171), persisted, editable, and loaded as Require when the stored value is unknown.
- Rationale: MG-171 decided that loopback traffic does not leave the computer. autocreator.md section 5 warns that local endpoints may forward data externally, so a user who runs such a server needs a way to require consent. Making the rule explicit removes the hidden special case.
- Alternatives: always require consent for loopback (rejected: changes MG-171 behaviour without an owner decision and adds a prompt for the common LM Studio case); per-profile policy (deferred: the profile editor does not exist yet).

## Decision 3: revocation is final for a chain; resume never grants
- Decision: keep MG-171's permanent `revoked_` flag; session grants are memory-only; an architecture rule limits `ConsentStore::grant` to user-prompt sites.
- Rationale: S435 says withdrawal must be as easy as giving consent and processing stops promptly. Consent is ongoing, and refreshing it means asking the person again, never assuming.
- Alternatives: let a re-grant reopen existing chains (rejected: a long-running autonomous task could resume after a brief revoke without the user noticing).
