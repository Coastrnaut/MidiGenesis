# Data model: MG-1964

- **PlanRepairPayload**: reasons (PlanReason list, hard), advisories (PlanReason list, soft), rejectedMgl (text, may be
  empty), lintText (text, may be empty).
- **ConflictLine**: label `hard` | `soft`, code, where. Distinct by (code, where); a soft pair equal to a hard pair is
  dropped; at most 20 lines per label, then one line "... N more <label> left out".
- No stored record changes (events, repair report, history).
