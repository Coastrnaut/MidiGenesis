# One REAPER kit for the 200-song pool (draft 1, for discussion)
Aim: every song through the same Native Instruments sounds, rendered without anybody present, so that the owner can screen 200 songs down to one album. One kit for all songs keeps the sound alike and the comparison fair. Nothing here has been loaded or heard yet.

How a sound can be loaded by script (to be proven, best first):
A. Battery 4 kits (.nbkt) and NKS presets (.nksf, for Massive X, Massive, FM8, Absynth 6, Super 8, Reaktor): put the preset's stored state into the plug-in from a REAPER script.
B. Kontakt instruments (.nki) and snapshots (.nksn): no known script route to pick a library. Either a stored Kontakt state, or the owner loads it once and we save the track as a template.
So prefer A where it sounds right and keep the number of B lanes small.

| Lane | First choice | Route | Spare |
|---|---|---|---|
| 01 Kick, 02 Snare, 05 Toms | one hard rock kit: Butch Vig Drums | B | Battery 4 factory kit (A) |
| 03 Hats, 04 Cymbals | Studio Drummer | B | Battery 4 factory kit (A) |
| 06 Machine percussion | Motor Impact (50 kits) | A | Body Mechanik (55 kits) |
| 07 Metal hits | Kinetic Metal, or metal cells of Motor Impact | B / A | Carbon Decay (54 kits) |
| 08 Big impacts | Damage | B | Motor Impact or Byte Riot (A) |
| 09 Picked bass | Scarbee Rickenbacker Bass into Guitar Rig 7 | B | a picked bass sound in Massive X or FM8 (A) |
| 10 Sub bass | Massive X | A | Super 8 |
| 11 Sequenced synth bass | Industrial Bass (50 presets) | A | Massive |
| 12, 13 Guitar chugs left, right | Electric Sunburst Deluxe and Electric Storm Deluxe, melody mode, Guitar Rig 7 high gain | B | synthetic guitar from FM8 or Massive into Guitar Rig 7 (A) |
| 14, 15 Wide chords, squeals | Electric Storm Deluxe into Guitar Rig 7 | B | as above |
| 16 Clean guitar | Electric Mint | B | FM8 |
| 17, 18 Lead, double or hook | Massive X, Absynth 6 | A | Super 8 |
| 19 Arpeggio, 20 Stabs | Super 8, FM8 | A | Massive X |
| 21 Dark pad | Darkwave Pads (50 presets) | A | Absynth 6 |
| 22 Choir, 23 Strings | Choir - Omnia, Session Strings Pro 2 | B | Absynth 6 choir-like, Massive X strings |
| 24 Piano and bells | Noire, or Kinetic Metal bells | B | FM8 bells (A) |
| 25 Drone, 26 Risers | Thrill, Rise and Hit | B | Absynth 6, Massive X (A) |

Use in the first 46 songs: every lane is an own part in 42 to 46 of them, except 18 (own part in 29, a double in 15). Drum lanes are a split of one General MIDI kit, so one key table per drum library is enough.
