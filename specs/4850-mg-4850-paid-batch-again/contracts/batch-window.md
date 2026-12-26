# Contract: batch window, list, status bar, closing

## Buttons by state

| State | Approve | Release | Pause / Resume | Stop | Rerun song |
|---|---|---|---|---|---|
| planned | in the window that planned it: starts the pilot; opened again: records only | - | - | - | - |
| running | - | - | Pause | yes | - |
| waiting for release | when the approval doesn't hold | when it holds | - | yes | when it holds |
| paused | when the approval doesn't hold | - | Resume, when it holds | yes | when it holds, but not while Pause is asked |
| stopped | when the approval doesn't hold | - | Resume, when it holds | - | - |
| refused, or stopped by itself, with songs never tried | - | - | Resume | yes | - |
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
  being sent to Claude Code." (none left: "No other song of this batch waits to be sent."; during the
  pilot also "[N] more songs wait for your Release."; not readable: "How many songs of this batch are not made yet can't be read ([code]). They may go
  on being sent to Claude Code."), then "[N] songs have already started; they finish
  first and can still cost." Answers "Stop after the current song", "Keep going", "Back" (preset, also Esc)
- After "Keep going", in the status bar: "The batch goes on without its window. Show the batch brings it back."; buttons "Show the batch (12 of
  15 songs)" and "Stop the batch"; after Stop: "The batch stops. [N] songs have already started; ..."
- When a hidden run ends: "Batch of songs: [the first line of the batch window]"
- Stop that can't be recorded: the text of MG-4852 (it holds in this studio only, with the reason); the window stays open
- A new request while a batch is being made: "A batch is already being made; its window is open. Wait for it, or press Pause or Stop there, before
  asking for another."; while one waits: "An earlier batch still waits for you; its window is open. Go on there, or press Stop there to ask for
  another."
- The Run page uses the same question and the same status bar words; its old question "A factory run is going" is gone (ruling 319)
- Menu: Tools > "Song &batches..."; list title "Song batches"; button "Open batch"
- Closing the studio: the same question without "Keep going", with "If you stop the batch, the studio closes when they have ended."; then in
  the status bar "The studio closes when the batch has stopped. [N] songs have already started; ..." or "Not closed: a batch of songs is being
  made."
- After Pause was asked: "[N] songs of this batch are not made yet. Pause was asked, so they aren't sent until you press Resume."
- After a step that ended by itself: "[N] songs of this batch were never tried. They aren't sent until you press Resume. [N] other songs ended without a song; Resume
  doesn't send them again. [N] other songs have no certain outcome; Resume doesn't send them again."; for a pilot "[N] more songs wait for your
  Release. Press Resume first, then Release."; while something else makes it "The Run page or another program is making this batch. It may go
  on sending songs to Claude Code."; not readable: "How
  many songs of this batch are not made yet can't be read ([code]). None is sent until you press Resume."
- With Stop as a choice: in the batch window "A stopped batch can go on with Resume, but only until the studio closes. Songs that
  Claude Code hasn't begun may be held; Resume doesn't send those again."; on closing the studio "After
  that, the batch window can't go on with a stopped batch."
- Closing the studio on a batch that waits for the person, title "A batch of songs isn't finished": "11 more songs wait for your
  Release." "If you close the studio now, the batch window can't go on with this batch later. The songs made so far stay in [folder]." Answers "Close
  the studio", "Back" (preset, also Esc); then "Not closed: a batch of songs waits for you."
- Status bar of a hidden batch that isn't running: "Show the batch (waits for Release)", "(paused)", "(stopped)", "(done)", "(not finished)";
  once "The batch is kept (waits for Release). Show the batch brings it back."; nothing for a done batch, which isn't kept

- When the end of a Windows session paused a batch, or came while one waited: at every next start, until it is finished or put away, the
  status bar button "A batch of songs isn't finished". Its box "A batch of songs isn't finished": "Windows ended the session before a batch of
  songs was finished. The studio sends none of these songs by itself.", "Songs never tried: 3 of 15. Songs that ended without a song: 8.", "Songs that had started and have no certain outcome: [N].
  They may have cost; they are not sent again by themselves.", then for the Run page "To go on, choose its folder in the Song factory, then
  press Continue and then Start on the Run page.", else "The batch window can't go on with this batch. The songs made so far stay in its folder.",
  and the folder. Answers "Don't show again", "Back" (preset, also Esc)

- A pause by the end of a Windows session: "Windows was closing, so the batch was paused. Press Resume to go on." (Run page: "Press Continue to
  go on."), while songs are under way followed by how many it waits for
- Closing the studio with a Stop that couldn't be written: "The studio closes when the batch has stopped. [...]" followed by the reason
- Continue on the Run page while the studio waits to close: "The studio stays open, because you pressed Continue. Close it again when you want
  to leave."
- "Stop the batch" in the status bar, and Stop in the window, stay available while the words say "Try Stop again"

- Held songs in the questions: "[N] other songs are held: Claude refused them or their reply isn't complete. Resume doesn't send them again."
  (one: "1 other song is held: Claude refused it or its reply isn't complete. Resume doesn't send it again."); in the box of the next start:
  "Songs that are held (refused by Claude, or the reply isn't complete): [N]."
- The question before a Stop ends with "The songs made so far stay in [folder]."; the status bar says the same when the window of a done batch
  is closed, and "The songs of the earlier batch stay in [folder]." when a new request takes its place
- Batch window after Continue on the Run page: "Continue was pressed on the Run page, so the batch is no longer stopped. No song is sent from
  this window until you press Resume." Resume and Stop are both available.
- Closing the studio and the box of the next start, when the batch waits for no Release and its folder has all its files: after "the batch
  window can't go on ..." also "The Run page can: choose the batch's folder in the Song factory, then press Continue and then Start on the
  Run page."

## Consent words (own commit, wait for the owner's yes)

- Button "&Approve again"
- "The approval no longer holds: [older than 24 hours / another version of the studio / another login / the model changed from A to B].
  Read the plan above and press Approve again. Nothing was sent."
- "Approved again. Nothing was sent; press Resume or Release to go on."
