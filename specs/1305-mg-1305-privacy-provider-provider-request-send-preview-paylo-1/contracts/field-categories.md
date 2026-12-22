# Contract: field categories and the handoff (MG-1305)

## Rendered block (after the "Redacted before sending" line)

```text
What leaves and what stays:
  Sent to <destination>: instructions; song facts (notes, chords, sections); title; track names
  Stays on this computer: your user name; this computer's name; file paths; e-mail addresses; keys; ...
  Sent when present, none in this request: <ids with present = false and where = sent>
```

Title and track names move between the two lines with the sharing choices. Keys appear only as the word "keys".

## Handoff

- Notice action id `inspectPayload`, label "Show what would be sent".
- Command id `actionInspectPayload`, label "Show what would be sent", needsSong false, mutatesSong false.
- Refusal when the session is closed: text "That provider session is closed; nothing was opened."
- Codes that offer it: `payload.not_approved`, `payload.mismatch`, `payload.policy_refused`, any `privacy.*`.
