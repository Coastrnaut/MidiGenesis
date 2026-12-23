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
7. **How is a cut-off file recognised?** Decision: two rules. Qt ends every settings file with a line end and writes a zero byte as text, so a last
   line without an end, or a zero byte, is damage. A cut exactly between two lines leaves a file without any trace; there a record outside
   the file decides. Alternatives: a closing line in the file (an earlier version, or a person, would not write it last; Qt sorts sections in
   the order it met them, so its place is not ours to choose); a checksum (see 2).
8. **Where does the record lie?** Decision: a small file beside a settings file, a value outside the groups in the registry and in a property list.
   Alternative: a key at the root of the settings file: it would be cut together with the rest. Alternative: the registry also for text
   files: tests and portable settings would then touch the person's registry.
9. **What if the record itself is broken?** Decision: it is one line with an end; anything else counts as "everything was stored once". It is
   replaced in one step by the system, so a half-written one is not expected.
10. **A deleted settings file.** Decision: strict (spec, Clarifications). The person sees the notes and chooses again. Alternative: also delete the
   record when the file is missing; that is the very case the rule is for.
11. **How is damage remembered until it was shown?** Decision: in the settings that were written anew. Alternative: compare the copies on disk at
   every start; the person may delete or keep them, so their presence says nothing about what was told.
12. **The last resort.** A file format of our own over the same path, as first written, is not strict: Qt keeps the entries of a path in memory and
   shares them between formats. Decision: a path of its own and a flag that the text check asks. Not even a temporary file means that the
   disk is full or locked, so nothing else can be kept either.
13. **Song backups.** Decision: go on making them and delete none. Alternative: stop them; then the person has fewer copies on the day something is
   broken. The space they take is shown and grows until the settings are confirmed (MG-4380).
14. **Limits of the approach**: without the record (a version before this one, or the whole folder removed) a missing file, a missing registry group
   and an empty file look like a new installation, and a mode without its mark is "never chosen".
