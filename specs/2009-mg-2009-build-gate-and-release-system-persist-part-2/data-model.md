# Data model

- **Register band**: lowest and highest pitch, both included (0 to 127). Valid when low is not above high. Default: invalid.
- **Role window**: the band in which a role's median pitch may sit after an octave move.
  Bass 28-52; Lead, Winds, Brass 55-81; Pad, Strings 45-91; Arpeggio 52-91; every other role 45-79.
- **Module edge row**: from, to, number of files, note. The note `cycle` marks both rows of a direct loop.

Nothing is stored and no format changes.
