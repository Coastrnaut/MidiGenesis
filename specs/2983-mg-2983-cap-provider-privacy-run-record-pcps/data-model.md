# Data model: MG-2983

## Inputs

- RoutingTable, ProviderProfileRegistry (MG-484/483), session roles (empty = default roles), `taskByRole` (role -> task id;
  absent = no task), RoleOutcomes (MG-1141), AnswerAttempts.
- **AnswerAttempt**: role, attempt (1..n in order), accepted (bool); when rejected: reason (code), path (JSON path, `/` = whole
  answer), message (clipped to 200 bytes).

## Output (Json object)

| Key | Content |
|-----|---------|
| roles | rows in run order: role, stage, route (`offline` or profile id), source (default/role/task), kind, origin, model, label (`missing` for kind/origin/model/label when the profile is not found; empty strings for offline), fallback (bool), fallback_code (`fallback` when none recorded, "" when no fallback) |
| announcements | one `offline fallback (announced): role <role>: <code>` per fallback outcome, run order |
| fallback_count | number of fallback outcomes |
| repair_turns | rows: role, attempt (>= 2), reason, path, message, outcome (`accepted` or `rejected`) |
| counts | first_answer_accepted, repaired_accepted, repair_rejected, not_repaired |
| unknown_roles | outcome or attempt roles outside the run order |
| problems | `profile missing: <role>: <id>`; `repair turn incomplete: <role> attempt <n>: <field>` |

Outcome per role (by its last attempt): 1 attempt accepted -> first_answer_accepted; >1, last accepted -> repaired_accepted;
>1, last rejected -> repair_rejected; 1 attempt rejected -> not_repaired. A role with an incomplete rejection is not counted.
