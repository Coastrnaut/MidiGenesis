# Quickstart: DAW and back

1. `midigenesis_ws export SONG --out song.mid`, change the file in any program, then `midigenesis_ws reimport SONG song.mid`.
2. `midigenesis_ws history SONG` shows the new version by `import`; `midigenesis_ws export SONG --revision <earlier id> --out
   old.mid` still works.
3. `midigenesis midi-export song.mgproj --dir out --name demo`, then
   `cmake -DEXPORT_DIR=out/demo -DOUT_DIR=run -DPREPARE_ONLY=ON -P cmake/owner/reaper_import.cmake`.
4. Owner only: the same command without `PREPARE_ONLY` and with `-DREAPER=...`, then `mg_repo_check daw-reaper-reports run`.

Tests: `ws.import.daw_reimport_provenance`, `daw.reaper_schema2_exact` (written, not run in this build phase).
