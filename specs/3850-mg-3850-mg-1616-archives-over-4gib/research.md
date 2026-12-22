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

## Results (2026-12-21, slot 1, Release Ninja build)

- `ctest -R "^(core\.archive_|core\.workspace_archive|test_workspace_archive)"` without the large tests: pass.
- core.archive_container_zip64 (planted): pass; new planted cases (a 32-bit size field and a 32-bit position field
  given their real values while the ZIP64 record still holds them) are refused as ws.archive.format "an entry's 32-bit
  fields do not match its ZIP64 record".
- core.archive_container_zip64_large: pass in 71.8 s (default writer and reader past 4 GiB; a 4 GiB - 1 cap still
  refuses with "the archive would exceed 4 GiB"; the 4 GiB - 1 reader limit still refuses).
- test_workspace_archive_large: pass in 255.4 s, 3/3 cases. Free space in C:/GIT/MidiGenesis-tmp before 563.71 GiB,
  after 562.73 GiB (reported, not compared; other agents and a gate used the disk); archive 4.40 GiB; the test folder
  is gone after cleanupTestCase.
- No docs/guides page states 4 GiB as the archive limit (T010: nothing to change).
- Changed by design: the default archive limits (4 GiB - 1 -> 64 GiB; import total 8 GiB -> 64 GiB); archives under
  4 GiB keep their bytes (core.archive_container_zip64 default-threshold comparison, existing archive tests pass).
