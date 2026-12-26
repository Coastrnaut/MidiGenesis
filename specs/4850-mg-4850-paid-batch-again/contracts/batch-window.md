# Contract: batch window, list, status bar, closing

## Buttons by state

| State | Approve | Release | Pause / Resume | Stop | Rerun song |
|---|---|---|---|---|---|
| planned | first approval, starts the pilot | - | - | - | - |
| running | - | - | Pause | yes | - |
| waiting for release | when the approval doesn't hold | when it holds | - | yes | when it holds |
| paused | when the approval doesn't hold | - | Resume, when it holds | yes | - when Pause was asked |
| stopped | when the approval doesn't hold | - | Resume, when it holds | - | - |
| incomplete, done | when the approval doesn't hold | - | - | - | when it holds |
| elsewhere | - | - | - | - | - |

Rerun song needs a chosen song that is held, failed, refused or uncertain. No button is the default button.

## Refusals of opening

`factory.ask.not_a_batch` (no plan of a batch), `factory.ask.unreadable` (names the file), `factory.ask.changed` (names the file).

## Words (defaults, for the owner)

- "This batch was opened again. Nothing has been sent."
- "[n] songs have no certain outcome or no song. Choose one and press Rerun song; nothing is sent again by itself."
- "Another program is making this batch. Nothing can be sent from here until it ends."
- Close, X or Esc during a run (ruling 315), title "A batch of songs is being made": "[N] songs of this batch are not made yet. They will go on
  being sent to Claude Code." (none left: "No other song of this batch waits to be sent."), then "[N] songs have already started; they finish
  first and can still cost." Answers "Stop after the current song", "Keep going", "Back" (preset, also Esc)
- After "Keep going", in the status bar: "The batch goes on without its window. Show the batch brings it back."; buttons "Show the batch (12 of
  15 songs)" and "Stop the batch"; after Stop: "The batch stops. [N] songs have already started; ..."
- When a hidden run ends: "Batch of songs: [the first line of the batch window]"
- Stop that can't be recorded: "The batch was not stopped: [reason]"
- Menu: Tools > "Song &batches..."; list title "Song batches"; button "Open batch"
- Closing the studio: the same question without "Keep going", with "If you stop the batch, the studio closes when they have ended."; then in
  the status bar "The studio closes when the batch has stopped. [N] songs have already started; ..." or "Not closed: a batch of songs is being
  made."

## Consent words (own commit, wait for the owner's yes)

- Button "&Approve again"
- "The approval no longer holds: [older than 24 hours / another version of the studio / another login / the model changed from A to B].
  Read the plan above and press Approve again. Nothing was sent."
- "Approved again. Nothing was sent; press Resume or Release to go on."
