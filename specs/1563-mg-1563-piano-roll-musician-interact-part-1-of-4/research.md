# Research: MG-1563

- R1 Keys: Ctrl+Enter (roll: add note) and Backspace (roll: delete, any modifier) are taken; Alt+Shift+A/D are unused in src/gui at 5a4c65af3e. Alternative rejected: menu-only actions without keys (fails AC-1 from the roll).
- R2 No-proposal key: call the existing accept/discard, which already report `selection.no_proposal`; no new message.
- R3 Ghost hit test: reuse `topDrawnNoteAt` over non-active drawn notes; ghost notes stay non-targets for every other gesture.
- R4 Key voice: mixing into the pulled PCM stream is the only way to keep the song playing with one sink; a second sink was rejected (device sharing differs per platform). Pre-rendered per-pitch samples avoid a render at press time; nearest-pitch resampling covers the warm-up. Open for the lead: whether the warm-up sound is acceptable, or the key should stay silent until its pitch is cached (then AC-4 holds only after warm-up).
