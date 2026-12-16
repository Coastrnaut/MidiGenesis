# Quickstart: Leave muted tracks out of the exported song file

1. Export a project that has a muted track: `midigenesis midi-export song.mgproj --dir out --name with --exclude-muted`.
2. Read `out/with` with `mg_oracle_smf out/with --project song.mgproj`: it reports no mismatch.
3. Compare with an export without the option: the muted track's name is in that song file only.

Test: `cli.midi_export.exclude_muted_song_file` (written, not run in this build phase).
