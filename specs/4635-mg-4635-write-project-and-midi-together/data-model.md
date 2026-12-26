# Data model: MG-4635

No stored format changes.

| Command | Rename order | Backup kept |
|---------|--------------|-------------|
| generate | project, MIDI | project (as today) |
| mgl compile | project, MIDI | project (as today) |
| mgl patch, mgl fill | project, plan | project and plan, when each replaces a file |
| studio song create --out-dir | song.mgl, song.mid | none (new folder files; refused if present without --overwrite) |
| export --routing | MIDI files, routing file | as today |

States after a stop: before the first rename, all old; after rename k, the first k files new and the rest old.
