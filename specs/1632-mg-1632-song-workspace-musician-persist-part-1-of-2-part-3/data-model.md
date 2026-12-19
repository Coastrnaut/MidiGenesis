# Data Model: Escape keeps the recovery journal

- **JournalOffer** (studio enum): `Restore | Keep | Discard` - the answer to the legacy recovery offer.
- **Recovery journal file**: unchanged format (MG-122). States: present and offered; kept (same bytes, offered again at
  next start); discarded (deleted after confirmation); restored (becomes this window's journal, MG-345).
- **Session journal after keep**: `<stem>-N<ext>` beside the kept file, written only by this window, cleared on its clean
  close.
