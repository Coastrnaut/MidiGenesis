# Quickstart: MG-1517

1. Build: `cmake --build --preset agent-ninja-release` (through the build token).
2. Run: `ctest --preset agent-ninja-release -R "backlog.cap_0172.ac01_studio_export_production_midi"`.
3. Expect: pass; the script prints nothing on success. A failure names the differing file or report line.
4. By hand: export one song with File > Guided export (song file, track files, stem metadata) and with
   `midigenesis midi-export song.mgproj --dir OUT --name <same name>`; the folders hold the same bytes and the dialog's status
   shows the lines the command printed to stderr.
