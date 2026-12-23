# Data Model: MG-3493

## RepairRequester (in memory)
- `role`: empty = the person; otherwise a role id (lowercase, `[a-z_]`, as RoleProfile.id)

## RepairResult (existing) for the new refusal
- `status` = "refused", `code` = "repair.not_permitted", `message` names the role, `originalHash` set,
  `repairedHash` "", `diff` "", `scopeChange` "", `violatedLocks` empty, `repaired` empty.
