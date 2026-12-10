# Data model: RP-203

- **Predecessor row**: name (B1, B2, F0 exit, MG-1096, ST, RP-196, RP-190, RP-197..RP-202), state {PASS, NOT PASS,
  BLOCKED}, source (ledger entry/commit), record that will hold the PASS, actor.
- **Gap row**: b141 §14 item, status {closed, closed by reference, open}, cite (v3 § / v6.6 §), next actor if open.
- **Literal row**: L2/L3/L6, found in v3 yes/no, differences.
- **Owner lines**: authority line (blank), count of other blank owner cells (target 0).
- **Registration note**: v3 line, change, reason, waits on.

Rule: no PASS without a committed record; H1 slot stays "<AT LOCK>".
