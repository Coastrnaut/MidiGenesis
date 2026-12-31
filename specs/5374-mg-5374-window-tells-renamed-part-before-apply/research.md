# Research: MG-5374

## Where the MGL window says it

- Decision: the first line of the preview text.
- Rationale: Apply works only with a current preview, so a person who applies has had the line in front of them. A refused Apply that shows a fresh preview uses the same text.
- Alternatives considered: the list of diagnostics (it is about faults in the plan, and a row there can look like something that blocks); the status line (the next message replaces it).

## Where the workbench says it

- Decision: a text line under the plan field, hidden while there is nothing to say.
- Rationale: Load plan replaces the song at once. The proposals and their comparison can't rename a part (their four operations don't touch names), so the plan field is the only place where a new name enters.
- Alternatives considered: a question before loading (one more step for every load); a preview step in the workbench (a new feature).

## The sentence

- Decision: the words of MG-5373 without its half about `--seed-keys`, because the studio has no such choice.
