# Contract: Claude keys window and keys import output (MG-4535)

Window summary (English source text, translatable):
- empty ring: "The key ring is empty and governs no sends."
- otherwise: "Key ring (for the lanes that use it): combined cap X, spent Y, reserved Z, remaining W. Active key: L. Paid dispatch through the ring
  stopped since D." (or "stops at D." when D is ahead)
- always: "The studio's own sends use the Claude account key and the budget in Provider studio > Cost and budget."

`studio keys import --file PATH [--dry-run]` JSON: `imported[] {line, label, cap_usd}`, `skipped[] {line, duplicate_of}`, `refused[] {line, code}`, `counts`.
No field holds key characters.
