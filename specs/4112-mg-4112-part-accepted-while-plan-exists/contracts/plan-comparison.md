# Contract: the plan in a merge, promotion or proposal acceptance (MG-4112)

Applies to: `studio proposals accept`, `studio branch merge`, `studio branch promote`, `midigenesis_ws merge|promote`, the
studio window's Promote candidate and Merge from branch (all through the selective merge).

1. The plan of each side is its plan content ("none" or the plan's hash); attached or detached does not count, and no lock
   does. A song that has its plan only as text (opened from a project file) has the plan of that text.
2. Incoming plan equal to the base's or the current side's: no plan conflict; the target keeps its plan; the merged state
   follows the studio edit's rule (MG-4053).
3. Incoming plan different from both: conflict `plan` / `plan_not_merged`, the sentence "Plans are never merged; the
   target keeps its plan.", the only answer `keep_current`; nothing is written until it is answered
   (`--answers plan:plan=keep_current`).
4. Locks (`ws.merge.locked`, `ws.service.locked`) and stale bases (`ws.service.stale`, exit 7) are refused as today.
5. A dry run reports the same result and writes nothing.
6. The result has the target's plan and the target's locks. A lock that only the incoming side has is not taken over; it
   stands in `left_out` as `region_lock:<id>` for bars, `lock:<kind>:<id>` for a track, section, chord or note, with
   `lock_not_merged`.
7. Locking bars leaves the plan attached. `studio plan apply` of a plan that leaves the locked bars as they are needs no
   `--replace` when the song's plan is attached, no note was edited by hand and no words are fitted to the melody (MG-4123); one that would change them is refused with `ws.service.locked` (exit 7), the lock named, nothing written.
