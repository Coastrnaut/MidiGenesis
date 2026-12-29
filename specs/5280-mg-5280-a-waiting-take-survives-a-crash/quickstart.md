# Quickstart

```bash
ctest --preset <preset> -R "mg_5280|mg5280|test_waiting_take|test_midi_recording|test_recording_belongs_to_song|test_mg4461"
```

By hand: arm a track, record, stop, end the program by force while the review is open, start it, open the song. Then Keep, save, end by force and open again: nothing is offered.

## Planted faults (written only; none was run, each waits for the owner's yes)

| Rule | Slot that must turn red | Fault |
|---|---|---|
| FR-001 | endedByForceComesBack | **stored only at close** (named in the scope) |
| FR-001 (order) | storedBeforeTheReviewIsShown | stored after `stateChanged()` |
| FR-005 | discardLeavesNothing, keepLeavesNothingOnceSaved | the file isn't removed |
| FR-005 (order) | endedByForceAfterKeep | removed at Keep, before the song is safe |
| FR-005 (autosave) | autosaveKeepsTheCopy | removed at the autosave |
| FR-005 (states) | cantBeDeletedNow | `done` is offered |
| FR-008 (twice) | storedThenEndedAsksNothing | the kept notes aren't looked for |
| FR-008 (noted early) | otherSongWhileRecording | the song is read at the stop |
| FR-007 | sessionEndWhileRecording | only a waiting recording is looked at |
| FR-008 | anotherSongShowsNothing, changedTrackRefuses | place and track aren't compared |
| FR-009 | otherWindowKeepsItsOwn, twoStartsOneOffer | the lock isn't asked, or given back after the look |
| FR-010 | cantBeStoredSaysSo | the failure is swallowed |
| FR-011 | damagedIsNamedAndLeft | a damaged file is deleted |
