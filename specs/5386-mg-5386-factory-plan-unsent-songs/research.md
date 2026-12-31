# Research: MG-5386

## Which songs belong to the new folder

- Decision: the new plan pins only the taken songs and keeps the song list's own check sum. A later command reads the same song list and drops every song that the plan doesn't hold, but only when the plan has `taken_from`.
- Rationale: there are three kinds of song lists (cells, brief pools, sheets). Writing a shorter list would need a writer for each kind; dropping songs after reading works for all, and no text is copied.
- Alternatives: a new song list file (a second file to keep and to mix up); a shorter list made by the person (that is today).

## Who closes the old folder, and when

- Decision: `writeConsent` does it as its last step before `consent.json` is stored. All other checks of the approval come before, so that a refused approval closes nothing.
- The other order (approval first) leaves both folders open if the program ends in between. It is kept as a planted fault.
- Closing at the plan would close songs for a plan that nobody approves.

## Keeping other runs out meanwhile

- Every run needs `runner.lock.claim` before it can write `runner.lock` (MG-3669). MG-5375's list uses the same claim. Under it the note is written after the songs have been read again.
- The claim is left behind when the program is killed inside. The next one takes it over after 120 seconds; until then the old folder counts as in use. That is the safe side.
- A runner that is taken for dead (its heartbeat is too old) but lives doesn't need the claim any more. So a run also looks for the note right before each start, where it looks for the withdrawal of the approval (`lastLook`).

## Which new folder

- Decision: the note names the new folder's full path and its run id (`run-id.json`). The run id alone can be the same for two folders planned in the same second with the same arm.
- An approval can be needed again (after 24 hours, a new login, a new cap). The stored `consent.json` holds `taken_from`; when it is the same as the plan's, the note was written before, so nothing is asked again. This also covers an old folder that was deleted.

## What the old folder refuses

- Decision: a start is refused as a whole when a song that it would send is taken. A rerun is refused when its song is taken. `factory interleave` looks at every run before its first start, so that no song of another run is sent first.
- When the command lines have changed too, the earlier refusal of MG-5375 comes first; its text names the taken songs.

## Stopping between the steps, in the test

- Decision: the test switch that exists already (`platform::setBeforeSaveForTest`, called right before a file of a given name is saved). A child process of the test ends itself right before `taken-over.json` is saved, right before `consent.json` is saved, and after the approval, without any clean-up. The product gets no new switch.
