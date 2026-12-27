# Data model: MG-4227

No stored data. Run-time state only:

- **Run network key** (composer session): the stored network settings key noted when a run takes its provider, now for a
  handed-in provider too; cleared when the run ends or is cancelled once.
- **Offline source** (composer session): answers whether the stored mode is Offline; used only for the status wording.
- **Factory route offline check** (studio factory route facts): answers whether the studio's stored mode is Offline; unset for
  routes made by the command line.
- **Live network source** (layer 2, per studio chain): returns the stored network settings, read before each request, once more
  after a name lookup, and about every 250 ms while the request runs.
- **Offline watch** (layer 2, per running Claude Code program): lives as long as the program; remembers whether it stopped it.
- **Outcome of a factory song that Offline touched**: `offline` (nothing started; state refused, still to be made) or
  `offline_stopped` (the program had started; state uncertain, may be charged). Both end the run paused with the code net.offline.
- **Kept reply kind** `complete_after_offline` in the call record: the answer was complete when Offline ended the program.
