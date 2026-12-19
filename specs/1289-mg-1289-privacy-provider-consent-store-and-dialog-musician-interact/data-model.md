# Data model: MG-1289

No stored data changes. In memory:

- `HandoffScope handoffScopeForOffer(offer)`: {session = offer.session, role = "" (every role), keys = {}}; nullopt
  when the offer has no session (paused request only).
- Panel: opener `bool(SessionId, role)`; action enabled = a row is selected, the offer has a session, an opener is set.
