# Contract: the plan in a merge, promotion or proposal acceptance (MG-4112)

Applies to: `studio proposals accept`, `studio branch merge`, `studio branch promote`, `midigenesis_ws merge|promote`, the
studio window's Promote candidate and Merge from branch (all through the selective merge).

1. The plan of each side is its plan content ("none" or the plan's hash); attached or detached does not count.
2. Incoming plan equal to the base's or the current side's: no plan conflict; the target keeps its plan; the merged state
   follows the studio edit's rule (MG-4053).
3. Incoming plan different from both: conflict `plan` / `plan_not_merged`, the sentence "Plans are never merged; the
   target keeps its plan.", the only answer `keep_current`; nothing is written until it is answered
   (`--answers plan:plan=keep_current`).
4. Locks (`ws.merge.locked`, `ws.service.locked`) and stale bases (`ws.service.stale`, exit 7) are refused as today.
5. A dry run reports the same result and writes nothing.
