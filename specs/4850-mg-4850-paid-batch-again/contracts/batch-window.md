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
- Close during a run, in the status bar: "The batch goes on without its window. Show the batch brings it back."
- Status bar button: "Show the batch"
- Menu: Tools > "Song &batches..."; list title "Song batches"; button "Open batch"
- Closing the studio: title "A batch of songs is being made"; text "[It waits for N songs that have already started; these can still cost.]
  If you stop the batch, no further song is sent, and the studio closes when these songs have ended. You can go on with the batch later:
  Tools > Song batches."; answers "Stop the batch and close" and "Keep the studio open" (preset, also Esc)

## Consent words (own commit, wait for the owner's yes)

- Button "&Approve again"
- "The approval no longer holds: [older than 24 hours / another version of the studio / another login / the model changed from A to B].
  Read the plan above and press Approve again. Nothing was sent."
- "Approved again. Nothing was sent; press Resume or Release to go on."
