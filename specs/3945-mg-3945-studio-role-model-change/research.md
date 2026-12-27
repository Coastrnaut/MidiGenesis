# Research: MG-3945

- **R1 Where the studio sends a role's work again.** Decision: the revision request panel (MG-505), the studio's path
  that sends a request about a role's stored candidate to a provider profile. Rationale: it is the one studio send that
  has both sides (the candidate's proposal detail and the request's profile/model) at hand. Alternatives: the role
  configuration panel (no send there); the role task runner (its own consent preview, outside this part).
- **R2 Which side to compare at a send.** Decision: the request about to be sent: the panel's fields for a new request
  (the gate runs before saving, so nothing is saved on a refusal), the saved request (`loadRevisionRequest`) for a
  resend. Alternative: save first and compare the saved request; rejected, a refusal would leave a saved request and the
  next send would save a duplicate.
- **R3 What "shown" means.** Decision: the change area's text, read before the send's own preview refresh, equals the
  line. Rationale: a
  plain, testable rule; a refresh after a later edit shows the new line, and a send with an unseen line shows it and
  stops. Alternative: a separate "I have seen it" tick; rejected as more than the AC asks.
- **R4 Unreadable proposal detail.** Decision: no line, no gate (clarification 1); the core offers no comparison then.
