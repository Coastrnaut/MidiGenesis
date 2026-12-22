# Research: MG-3850

- Decision: one limit of 64 GiB for export cap, reader archive limit and import total. Rationale: export must never
  write what import refuses (the slice-1 invariant), so both move together; 64 GiB bounds a hostile or runaway archive
  while leaving room for many large assets. Alternatives: no limit (removes the bomb guard), 16 GiB (tight for a
  multi-stem project).
- Decision: ZIP64 extra length rule. APPNOTE 4.5.3: the ZIP64 extra holds only the fields whose 32-bit value is
  0xFFFFFFFF, in a fixed order. MidiGenesis writes exactly that, so a reader rule "the extra's length equals 8 x the
  number of marked fields" is exact for our archives and catches a planted real value in a field the extra also carries.
  Alternative: compare each 32-bit value with the extra value (cannot work: an unmarked field means the extra is not
  read at all).
- Decision: real test data: one 0.9 GiB source file named as five assets (each under the 1 GiB per-asset limit), so the
  archive is about 4.5 GiB and the source costs only 0.9 GiB of disk. The source file is deleted after export.
- Decision: free-space need 14 GiB: source 0.9 + archive 4.5 + export verification copy 4.5 (removed when export ends)
  = 9.9 at the export peak; import peak: archive 4.5 + staging 4.5 + imported assets 4.5 = 13.5. Measured with
  std::filesystem::space on the test's temporary folder.
- Decision: the Qt test uses QTemporaryDir under the system temporary folder and removes it in cleanupTestCase and on
  every early return; it prints free space before and after.
