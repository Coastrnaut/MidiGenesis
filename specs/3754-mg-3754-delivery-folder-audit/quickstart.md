# Quickstart: MG-3754

`ctest -R "^cli\.delivery_audit$"` writes a planted folder (two charts exported to MIDI with SOUND programs, one text
file) and its manifest, then checks: complete folder exit 0; removed/changed/added files named with exit 5; a track or
program difference named; JSON stable across two runs; malformed manifest exit 2; missing folder exit 3.
