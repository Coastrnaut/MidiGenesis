# Contract: going back over locked material (MG-4688)

| Caller | Going back changes locked content | Result |
|---|---|---|
| person in the studio (interactive, no override) | yes | refused `ws.service.locked`, nothing stored |
| person in the studio | no (lock marks or unlocked material only) | stored |
| command line without `--allow-lock-override`, lock cleared | any | refused `ws.service.lock_override_required` (unchanged) |
| command line with the override | yes | stored, author `<driver>:lock-override` (MG-1226, unchanged) |
| agent | lock summary changes | refused `ws.service.not_permitted` (unchanged) |

Message (owner wording, draft), by kind (research recheck 2026-12-25):
A locked chord is named by its symbol and bar ("chord G in bar 3").
- restore: `going back would change locked material: <material>; unlock it first, then restore again; nothing was stored`
- undo: `going back would change locked material: <material>; this step cannot be undone while it is locked; to go
  further back, unlock it and restore the version you want (Edit > Restore version...); nothing was stored`
- redo: `going back would change locked material: <material>; this step cannot be redone while it is locked; unlock it
  and restore the version you want (Edit > Restore version...); nothing was stored`

Shown in the studio after "Nothing was undone:" / "Nothing was redone:" or the restore failure line.

Not part of this contract: whether a locked bar still sounds as before. Only the content of the locked material is compared; a change elsewhere
that makes a locked bar sound different doesn't hold going back (MG-3561, clarification of 2026-12-24).
