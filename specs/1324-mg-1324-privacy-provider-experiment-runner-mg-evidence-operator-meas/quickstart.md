# Quickstart: record leak scan (MG-1324)

Agent part (planted files only):

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_evidence mg_kit_hex2bin
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0038\.ac01_scan_record_before_leaving_private_r|evidence\.record_scan_.*)$"
```

Expected: `record scan: OK`. The script plants a folder with one leak of each kind, a clean file, a nested leak, a stored
zip with a leaking entry, a compressed zip, a `.git` folder and an empty folder, and checks each exit code, line and
kind, that no matched text appears in the output, that file hashes are unchanged, and that a "keys only" run (planted
fault) misses three kinds.

Operator part (never an agent): before copying a record out of MidiGenesis-out, run
`mg_evidence record-scan <run folder> --personal <own list>`; copy only on exit 0. On
exit 7 the report names what was not checked: unpack, convert to UTF-8 or remove it, then scan again. On
exit 5 look at each named line; a false hit is changed or left out in a copy of the record. The page for the operator is
"Check a run folder before you share it" in docs/guides/privacy-security.md; all limits are in contracts/record-scan.md.
