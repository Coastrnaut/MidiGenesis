# Quickstart: MG-3558

Not run yet; for the one full test run.

1. `ctest -R "locks_before_saving|mcp"`: the check program prints `locks_before_saving_check: OK`.
2. By hand: lock a section of a project in the studio, then
   `midigenesis beat-feel SONG.mgproj --track Lead --delay-beats 1 --delay-ms 30 --out NEW.mgproj`. The locked bars are the same in both files.
3. `midigenesis mgl patch` with `adjust_track` on a track that plays in the locked section: exit 5, the text names the section, no file is written.
4. Ten songs without locks: the same command from the program before and after this feature; compare the files byte by byte.
