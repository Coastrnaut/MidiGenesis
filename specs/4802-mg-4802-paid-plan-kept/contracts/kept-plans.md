# Contract: kept plans of Compose

## Notice

Key `compose:plan_kept`, severity Warning, one at a time.

- Title: "A paid AI plan is kept"; for an answer that is no valid plan "A paid AI answer is kept"
- Text after a job: "The AI's answer had arrived, but its song is not in place." At the start: "No song was made from it yet."
- Safe, first sentence, by where the text is:
  - on disk: "It is saved on this computer."
  - on disk, but an earlier one is only in the window: "It is saved on this computer. An earlier answer is not: it is kept only until you close the studio."
  - its file could not be written: "The answer could not be saved as a file. It is kept only until you close the studio."
  - denied: "This answer isn't stored as a file, because a safety check refused it. It is kept only until you close the studio."
- Safe, second sentence: "You can make the song from it without asking the AI again." For no valid plan: "You can read it, but no song can be made from it."
- Button: "Show the plan" or "Show the answer" (`showKeptPlans`)

At the start only valid plans are named.

It is resolved when no unused plan is left. The classic window says in its status line: "The AI's plan is kept: Generate > Kept AI plans..." ("The AI's answer is kept: ..." when no song can be made from it), after the sentence above when a text is only in the window.

## Window "Kept AI plans"

Opened by the notice and by Generate > "Kept AI plans...". Not modal to the program's other windows; one per studio window.

- List: newest first; date and time; "(used)" behind a used plan; "(not saved as a file)" behind an unsaved text; "(cannot be read)" behind a file that cannot be read, with "The answer cannot be read: <file> (<reason>)" beside the button.
- Answer box (MG-4260): where it is stored, show, copy, save as a file, delete.
- "Make the song from this plan": on only for a valid plan; the reason stands beside it otherwise. It starts a Compose job without a request.
- Without a plan: "No plan is kept."

## Closing the studio

For each answer that is only in the window: this window opens with the answer chosen, and the question of MG-4260 is asked ("This answer was paid for and is only in this window. If you go on, it is lost." - Save as a file..., Discard the answer, Go back). After "Go back" the status line says "Not closed: an answer of the AI is only in this window."

## Refusals before a send

- "Not sent: the AI's plan could not be kept on this computer (<folder> cannot be written)."

## Promises

1. A plan answer is on disk before its text is checked, a second request is sent or a song is composed.
2. No request at the start, on opening the window or on making the song.
3. A failed write is followed by no further request of this Compose.
4. A denied answer is never written.
