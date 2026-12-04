# MG-520 Piano key audition: research notes

Round 3 research note. No new source ID was needed. S300 and S151 were already registered, and their informs lists now include MG-520. Both pages were re-read live on 2026-11-30 as read-only fetches, the sections named below were the ones read, and all claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S300 | The Qt Company, QWidget class (Qt 6) | Events (focusOutEvent, mouseReleaseEvent, leaveEvent); mousePressEvent | When a widget loses keyboard focus, its focus-out handler is called. A widget that received a mouse press also receives the release, even if the pointer was dragged outside it. The exception is a popup that opens while the button is held, which takes the mouse events away. | A release alone can be lost. Stopping on focus loss, hide, Escape and application deactivation, plus a finite 4 s note, rules out stuck notes. | Stopping on release only (rejected: popups and focus changes can swallow the release). | `test_key_audition` everyStopPathLeavesNothingSounding |
| S151 | The MIDI Association, Summary of MIDI 1.0 Messages | Channel Voice (Note On/Off); Channel Mode (c = 120 All Sound Off, c = 123 All Notes Off) | Note On is sent when a key is pressed and Note Off when it is released. All Sound Off turns oscillators off with their envelopes cut to zero as soon as possible. | An audition is a press/release pair. Every cancel path acts as an immediate all-sound-off: the transport is stopped and released, and the release tail is not played. | Letting the rendered release tail finish after a cancel (rejected: it sounds like a stuck note). | `test_key_audition` pressPlaysTheActiveInstrumentAndReleaseStops |

Limitations:
- Auditioning takes the single shared transport, so it preempts song playback (MG-512 rule). The audition is not mixed over the song.
- The studio's legacy roll had no keyboard area, so a strip was added beside it. The MG-407 layered roll is not yet in the studio; its viewport mapping is supported and tested.
- No speaker or listening result is claimed.
- The strip shares a container with the roll, so the centre focus region is now `pianoRollArea`; keyboard.md and test_focus_traversal were updated to match. When its area is narrower than 160 px, the strip hides itself so the roll keeps its room. This happens in the offscreen test layout, where the centre is only a few pixels wide.
