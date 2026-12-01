# Research: MG-461 Provider handoff UI

New source S823 (NN/g, confirmation dialogs); reused S310 (Amershi et al., G1/G2: make clear what the system can do and
how well), S821 (user control and freedom) and the MG-494 sources for unknown outcomes (S790).

## R1 Confirm at the moment it matters, specifically

- Decision: a specific preview first (what moves, what stays and why, the exact context, the budget). The consent check
  runs only when the person presses Hand off, and only for provider targets. Declining changes nothing.
- Rationale: S823 reserves confirmations for consequential actions and asks for specifics and no affirmative default.
  Handing work to another provider can send song data elsewhere and cost money.
- Alternatives: ask for consent while browsing targets (rejected: early prompts are clicked through).

## R2 Durable context, not conversation

- Decision: the preview shows the MG-361 role context (minimized, from the workspace).
- Rationale: autocreator.md section 6 says a handoff reads durable structured musical state. It also keeps the
  payload a person reviews the same as the one a provider would receive.

## R3 Never resend finished or uncertain work

- Decision: done, in-progress and unresolved tasks stay. The MG-494 router refuses unresolved ones anyway, and the
  preview explains this before any refusal.
- Rationale: S790 notes that model answers are non-deterministic, and outcomes may already have been charged.
