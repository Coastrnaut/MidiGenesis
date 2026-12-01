# Data model: MG-431 Piano roll integration gate

- **Gate fixture**: stressSong(431, 7000, 160) + meter 3/4 from bar index 80 + track index 1 locked + 3 locked notes on
  track index 3.
- **Revision trail**: list of (step, token, sequence, songHash); sequence parsed from "w1-<sequence>-<hash>".
- **Colour map**: track ID -> expected fill colour (palette) computed once.
