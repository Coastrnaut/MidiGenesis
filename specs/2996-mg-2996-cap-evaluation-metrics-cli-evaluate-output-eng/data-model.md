# Data Model: MG-2996

- **Root event map**: (track index, note index) -> root event string ("<pattern>#<n>", "" when untraced).
- **LeadRepetition additions** (written only when traced): marked_bar_copies (int >= 0), distinct_bars (int >= 0: different bars), unmarked_copies (int >= 0: bars written out again), loop_filled {distinct_bars, unmarked_copies, sounding_bars} (present only when flagged), traced (true).
- **Findings**: `melody.looping` (as MG-1264, runs broken by marked copies); `melody.loop_filled` (one per flagged lead, advisory).
