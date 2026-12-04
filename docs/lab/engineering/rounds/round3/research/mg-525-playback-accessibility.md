# MG-525 Playback accessibility: research notes

These are Round 3 research notes. The pages were read in read-only fetches on 2026-11-30, covering the sections named below, and every claim is paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S608 | W3C WAI, Understanding SC 4.1.3: Status Messages (WCAG 2.2) | Intent; Examples | A status message reports a result, a waiting state, progress or an error without a change of context. It must be programmatically identifiable, so assistive technology can present it without it receiving focus. | A transport status label that never takes focus and announces changes is a status message in the sense of SC 4.1.3, applied to a desktop app by analogy. | Moving focus to the transport (rejected: changes context). Announcing every tick (rejected: too verbose). | `test_playback_accessibility` focusNeverMovesDuringPlayback |
| S609 | The Qt Company, QAccessible Class (Qt 6) | updateAccessibility(); Event enum (NameChanged, DescriptionChanged); Role enum (StatusBar) | Servers notify clients of changes through updateAccessibility and should check isActive to avoid costly notifications. NameChanged reports a change to an object's name. | A NameChanged event, sent only when the text has changed and throttled to one per second while playing, informs a screen reader without chatter. | Live-region emulation (not available in Qt Widgets). | `test_playback_accessibility` announcementsAreThrottled |

Limitations:

- No screen-reader output was observed. NVDA and Narrator listening checks are owner-pending. The tests count the announcements the status label sends; they do not check what is spoken.
- WCAG is written for web content. The studio follows SC 4.1.3 by analogy, using the platform accessibility API that Qt exposes.
