# Research: MG-4379

1. **How does a loss look to the program?** Decision: do not rely on Qt's status. Qt 6.11.1 reports a damaged header only to the first reader
   in a program, does not report a damaged line right after opening, and one unrelated write rewrites the file as valid without the lost
   lines (seen in the runs of the sweep of 2026-12-23, logs in `MidiGenesis-tmp/batch-p-logs/damaged-settings-sweep-run/`). So the lines are
   checked by the rule that MG-4173 introduced. Alternative: the status alone; it misses every reader after the first (the first plant).
2. **How is "lost" told from "never chosen"?** Decision: a mark beside the value. For the Provider studio group no mark is needed: every save
   since MG-292 wrote all limits together with a version, so one of these lines without a limit is a loss. For the mode there was no such
   companion, because MG-4110 stores host lists without a mode. Alternative: a checksum over the settings; every other writer of the same
   store, older versions included, would break it.
3. **Where is a paid request stopped?** Decision: in the budget layer, through a field of the limits. All ways take their limits from the
   same functions, so no page can forget it. Alternative: a check on each page; the sweep found the faults exactly where pages differ.
4. **Which requests are paid?** Decision: the rule of RP-179 that is already in the factory: Claude at an address that is not this computer, or
   a compatible server elsewhere. It counts with a stand-in adapter too, so tests can prove it.
5. **What happens to the damaged file?** Decision: copy, tell, then let Qt write it anew. Alternative: leave it damaged for good; then the
   person could never put a setting right, and each close would still try to write. Alternative: only refuse to write; used when no copy
   is possible, with a temporary file for this run.
6. **Which settings count as lost after damage?** Decision: all protecting ones. Alternative: trust the lines that can be read; a line of
   another section can end up in the wrong place when a header is lost, so what is left is no proof.
7. **Limits of the approach**: a missing file, a missing registry group and an empty file look like a new installation. A cut exactly between two
   lines is not damage by rule 1; marks and companion lines then decide. A mode of an earlier version without its mark is "never chosen".
