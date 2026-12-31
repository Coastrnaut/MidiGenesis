# Research: MG-3988

## Where the rule lives

- Decision: in `applyPlanValueDecisions`, which receives the reviewed draft.
- Rationale: the window, `studio song create` and `adoptAndStart` all call it. `adoptAndStart` runs it again on the resolved draft and must get the same decisions, which holds because each outcome is stable when applied twice.
- Alternatives considered: a rule in the window only. Then the stored record, which `adoptAndStart` makes itself, would still say `brief_kept`.

## The brief's value when the box is off

- Decision: the function also puts the brief's value in when the draft holds the plan's value and the box is off.
- Rationale: the window did this in its own loop; the core left the plan's value in the draft while the record said `brief_kept`.

## Comparing keys

- Decision: `mgl::sameKey` on `planKeyFromText` of both texts; if one can't be read, the texts are compared.
- Rationale: "Gm" and "G minor" are one key. An unreadable text equals neither, so it goes on to `generationPlanText`, which refuses it with the field's name.

## How a typed value sets the box

- Decision: the editor sends a signal with the field's name when tempo, metre or key changes outside filling. The flow reads the form and compares.
- Rationale: MG-1280's test fills the editor with the plan's tempo by `setDraft` and expects the brief's value; that is no typing. That test stays unchanged.
- Alternatives considered: comparing on every change of the content. It can't tell filling from typing.

## A saved plan that is shown again

- Decision: when a saved plan of the AI plan in review is shown, or the review step opens with content of it, fields that hold the plan's value tick their boxes; none is unticked.
- Rationale: ruling 361: saved edits survive a restart. The AI's own draft always holds the brief's value in a differing field, so the plan's value can only be the person's.

## The command line

- The reviewed plan there carries the brief's values (`restoreBrief`), and the differences were measured against the same brief, because a changed brief gives another draft branch. A third value can't arise today. The shared rule is tested in the core.
