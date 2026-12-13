# Quickstart: See the articulation events before the export

1. `midigenesis midi-export song.mgproj --articulations keyswitch-basic --preview` and read the list.
2. Export with the same options, then `mg_oracle_smf --dump` on the song file: the same keys at the same ticks.

The tests are written and not run in this build phase.
