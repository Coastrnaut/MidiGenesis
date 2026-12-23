# Research: MG-4210

## What happens today

- The command line reads `--dialect` and gives it to the run in memory. `run.json` doesn't hold it. A later `factory run` starts with `unknown`.
- With `unknown`, a cut inside a line is held at once with only the place of the cut in the note.
- A brief pool names the dialect at every command, so it is never lost there.
- The studio's run page and a detached start call the same runner and also start with `unknown` for a cell list.

## Decision 1: the dialect becomes a field of the plan, only when it was given

- **Why**: the plan is what a person approves, and later commands already read their settings from it. Leaving the field out keeps old hashes.
- **Other ways**: a separate file beside the plan (not covered by the approval); always writing `unknown` (changes every new plan's hash).

## Decision 2: another dialect is refused with its own code

- **Why**: the general refusal for a folder that belongs to another run doesn't tell the person what differs. The change of the purpose already
  has its own code, `factory.purpose_changed`, and this follows it.
- **Other ways**: using the new value (the approval would no longer hold); using the planned value silently (the person would not notice).

## Decision 3: an older plan is not extended

- **Why**: a changed plan needs a new approval, and songs may already have been sent under it. The dialect can still be given at the run.
- **Other ways**: re-planning as for the cost cap. That is right for the cap, because it must be possible to raise it in the middle of a run.

## Decision 4: the words of the held cut are added at the end of the note

- **Why**: programs and people who look for the place of the cut find it unchanged.
