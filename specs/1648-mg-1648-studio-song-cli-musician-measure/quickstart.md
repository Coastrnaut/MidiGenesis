# Quickstart: motif discovery

1. Build Release (agent wrapper) and run `ctest -R backlog.cap_0234.ac01_untagged_motif_found_ostinato_not`: expect
   `song_measure_check motifs: OK`.
2. `midigenesis_studio_core studio melody motifs --input song.mid --json` on a generated song: exit 0, schema
   `mg.studio.melody_motifs/1`.
3. `... --track 99`: exit 2, `studio.usage.track`.
