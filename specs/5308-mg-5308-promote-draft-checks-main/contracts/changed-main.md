# Contract: a changed main at Promote draft (MG-5308)

For the window this goes with the line "main changed after the promotion was given its version of main" of
[MG-4704's contract](../../4704-mg-4704-promote-draft-through-merge/contracts/promote-and-record.md). The core call `promoteDraft` is unchanged: another main than the one it is given is
refused with `ws.service.stale`.

| Case | Result |
|---|---|
| main changed since the window last showed it | question (No is the default and Escape); nothing is stored before a yes |
| No | nothing stored; the window shows the new main when it is on main |
| yes | the promotion as before, onto the main that was asked about |
| main changes while this question or the one about places is open | nothing stored; the question comes again with the newer change |
| new version, same content | no question |
| song open for reading only | no question; refused as before |

Question (all words are drafts for the owner): "Main changed since this window last showed it:" + one line for each place + "The draft is merged into main as it is now; conflicting changes
still stop the promotion. Your yes is for this version of main only. Promote the draft anyway?" With more than 12 places: 12 and "and N more".
When it can't be named: "Main changed since this window last showed it. What changed can't be named."
Status after No, on main: "Not promoted: you said no because main changed. Nothing was stored. The window shows the new main now." On another branch, often
the draft: "Not promoted: you said no because main changed. Nothing was promoted."

Places: "track 10 (Bass) bar 3, 1 change", "track 5 (Pad): added", "track 5 (Pad): removed", "track 5 (Pad): its settings", "the chord in bar 4", "the section at bar 9", "the lock of ...",
"a locked region", "the title", "the key", "the tempo", "the metre", "the plan", "the song's rules", "other song settings", "other details of the song".
