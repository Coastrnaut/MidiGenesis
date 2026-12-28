# Research: An approval names only the draft that belongs to it

All findings are from reading the code at 44753e9e59. Nothing was reproduced in a run before the repair.

## Does MG-4749 already close the case?

- Decision: repair the rule as well.
- Rationale: MG-4749 stores each answer of a resumed run as it arrives and compares its music. When that store fails, the older draft kept the id, and the
  answer counted as stored. The approval still looked a draft up by its id.
- Alternatives considered: rely on MG-4749 alone. The failed store would stay silent.

## Where is the comparison made?

- Decision: a wrong entry is removed where the session is saved and where an answer arrives. The count of unsaved changes stays a count by id.
- Rationale: the count is asked often, and an entry that doesn't belong to its change never survives a save.
- Alternatives considered: compare the music in the count too. It would read stored versions at each question and be a second copy of the rule.

## What is "the same music"?

- Decision: the existing comparison `sameMusic` of the workspace library.
- Rationale: it leaves out locks, the copy of the plan text and private marks; the window uses it for MG-3947 and MG-4044.
- Alternatives considered: a comparison of notes only. A changed tempo or chord would then not count.

## Is `edited` stored or worked out?

- Decision: worked out when a version is read, as before.
- Rationale: no stored record changes, and older approvals get the right word too.
- Alternatives considered: a new stored field. Older versions would keep the wrong word.
