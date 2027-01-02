# Data model (MG-4967)

- **Moved section** (computed, not stored): first and last bar (from 1), the section that stood there (empty in a song without sections), the
  section that stands there now (empty when none), and, without sections, the first bar in which the music stands now.
- **Context finding** `form`: also the words of the moved sections, and whether the borders are as before (then its bars are the moved bars).
- **Reason of an inbox outcome** (`mg.conflict/1`): a new kind `section` with the same words. Older readers show kind and detail as text.
