# Research: MG-1080

## R1 Cut after redaction on a character boundary
- Decision: one helper; today `redactText(...).substr(0, 400)` can split a UTF-8 sequence (invalid JSON string bytes).
- Alternatives: cut first then redact (rejected: a secret straddling the cut leaves a fragment).

## R2 Detection without changing the scanner
- Decision: use the scanner's per-pass counts on each line (a count > 0 is a finding).
- Rationale: MG-1031 owns the grammar; the leak check reuses it so both agree.
- Alternatives: a second pattern list (rejected: two grammars drift).

## R3 Where minimisation is missing
- Decision: the composition context is minimised (MG-488); the developer tool's brief and tool-result text are not
  passed through `redactText` today, so they are the additions.
