# How to check it

    ctest --preset agent-ninja-release -R "^(test_close_asks_about_a_take|test_verb_reply_kept|test_midi_recording|test_studio_shutdown|test_save_keeps_the_song|backlog\.mg_4461\..*)$"

| Requirement | Test slot (`test_close_asks_about_a_take`) | Planted fault that turns it red |
|---|---|---|
| FR-001, SC-001 | waitingTakeIsAskedAbout (song file, song folder) | the question isn't called |
| FR-002, SC-003 | goBackKeepsTheTake (button, Enter, Escape) | Go back discards |
| FR-003, SC-002 | keepPutsTheNotesInTheSong (both kinds, reopened) | the take is quantized |
| FR-004 | refusedKeepStaysOpen (locked track) | closing goes on after the refusal |
| FR-005, SC-001 | runningRecordingIsStoppedAndAskedAbout, emptyRecordingAsksNothing | a running recording isn't stopped |
| FR-006, SC-004 | noTakeNoQuestion | the question comes always |
| Edge: Cancel in a later question | keptTakeStaysAfterCancel (Undo takes it back; the review window shows no old take) | the take is discarded when closing is cancelled |
| Edge: the song can't be saved after Keep | saveFailsAfterKeep | the take is written again at the next close |
| Edge: order | `answerIsAskedAboutBeforeATake` in `test_verb_reply_kept` (stand-in answer) | the take is asked about first |

FR-007 (the guide's paragraph) has no planted fault: no test reads the guide's paragraph, so taking it out can turn nothing red. It is checked by reading (T004, docs/guides/professional.md 901-907). The row "FR-007 | the guide's text check | the paragraph is missing" was dropped on 2026-12-28 for that reason (outside reader's T006 verdict, closeout/box-verdicts-g14.md, fourth batch).

By hand (needs a MIDI keyboard): Transport > MIDI devices, Record arm active track, record a few notes, stop, close the window.
