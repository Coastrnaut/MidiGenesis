# Contract: Promote draft and the saved proposal author (MG-4704)

## Promote draft (studio Run controls, collaborative and autonomous)

| Case | Result |
|---|---|
| unsaved edits on main | refused `ws.edits.unsaved` (unchanged) |
| conflicts not about locks | refused `ws.merge.conflicts` (unchanged text) |
| conflicts over material locked on main | main's material kept; the part is left out and named |
| draft candidate rejected (fast-forward, full or partial) | refused `ws.promote.rejected` (unchanged text), nothing stored |
| semantic findings | **held (`ws.merge.semantic`)**, nothing stored; the studio names the places and asks, default No (FR-011, owner wording) |
| exactly these findings accepted for exactly this draft version | stored as the cases below; the version's scope records `accept_semantic=<n>` |
| another finding or another draft version than the person was shown | held again (`ws.merge.semantic`), nothing stored |
| main unmoved | one version equal to the draft, two parents, decision Promote (unchanged); musical findings hold it as for a moved main (`ws.merge.semantic`, T018) |
| any case that stores | the version and the session's promotion record in one step (FR-009) |
| main changed after the promotion was given its version of main | refused with `ws.service.stale` (as before this feature); nothing is stored. A main that changed before that, since the window last showed it: MG-5308 names the change and asks |
| main moved, nothing left out | one merged version, two parents, decision Promote (unchanged) |
| main moved, parts left out | **one version, one parent (partial), decision Promote; the line names the left-out parts** (owner wording) |

Question, draft for owner wording: `With this draft, main gets <n> place(s) that may sound wrong and that it does not have
now: <list> If you say yes, they go into main as they are. Nothing checks how they sound, and a later promotion does not
name them again. Your yes is for these places in this version of the draft only. Promote the draft anyway?`
After No: `Not promoted: you kept main as it is because of the places that may sound wrong. Main is unchanged.`

Studio line, draft for owner wording: `main has one new version: draft <name> merged (<n> change(s) taken; main edits
kept; left out: <items>); the draft is kept.` Items of one reason are named together: `track 10 (Bass) bar 3, 1 change (locked)`;
several reasons are separated by a semicolon.

## Saved session record (`proposals[]`)

New optional member: `"author": {"kind": "offline_engine"|"provider"|"person", "provider": "...", "model": "...", "mock": false}`.
Readers that do not know it ignore it; records without it load as before. Written cut to kind 64 and provider and
model 128 bytes, at a whole character (FR-010).
