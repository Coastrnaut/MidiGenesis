# Research: MG-3060

## R1 Is a channel-only change refused today?
- Decision: yes for a locked track (whole-track equality in `lockViolations`); no for an unlocked track sounding in locked bars (`enteringChanges` compares controllers and the program only). The feature names the first and adds the second.

## R2 Keeping the MG-3558 text
- Decision: append details after "(its settings would change)" instead of replacing it.
- Rationale: locks_before_saving_check.cpp:126 matches the words including ")"; the MG-3558 contract lists that text. Replacing it would need an edit to a gated spec.
- Alternative: replace the words inside the parentheses; rejected for that reason.

## R3 Setting names and values
- Decision: channel (1..16), program (0..127 as stored), muted, solo (on/off), role (role name), engine, group, name (quoted), source route ("port P channel C" or "none"), controllers ("N to M events"); listed comma-separated in that order.

## R4 Channel in locked bars
- Decision: inside `enteringChanges`, under the existing `kRegionControls` gate and "sounds in the lock" test, append "channel" to the names list.
