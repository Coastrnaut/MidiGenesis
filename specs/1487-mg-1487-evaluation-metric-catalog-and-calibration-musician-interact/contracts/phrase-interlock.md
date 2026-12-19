# Contract: phrase-anchored interlock (MG-1487)

`Result<PhraseInterlock> phraseInterlock(const Composition& song, int firstBar, int bars)` — read-only, deterministic.

- Grid: `detail::makeSixteenthGrid(song, rhythmSettingsFrom(song))`; slot of an onset `g.slotOf(start)`, its bar `g.where(slot).first`.
- Phrase bars (0-based) [firstBar - 1, min(firstBar - 1 + bars, lastSongBar + 1)); phraseSlots = sum of `g.slotsIn(b)`.
- Parts with at least one onset slot in the phrase; fewer than two: unknown "fewer than two parts with notes in the phrase".
- Busiest = max slots in the phrase, earliest track on ties. busiestSlots == phraseSlots: unknown
  "the busiest part occupies every grid slot of the phrase". Else share = (unionSlots - busiestSlots) / (phraseSlots - busiestSlots).
- `std::string phraseInterlockText(const PhraseInterlock&)`:
  - `bars <a>-<b>: busiest <part> (<s> of <n> slots; whole song: <part>), others fill <f> of <gaps> gaps (<share>)`
    with share printed to 3 decimals, or `bars <a>-<b>: unknown (<reason>)`
  - per other part: `  <part>: <slots> slots, fills <fills> gaps`
